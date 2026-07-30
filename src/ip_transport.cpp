#include "../include/visca/ip_transport.hpp"
#include "../include/visca/visca_types.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/udp.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/system/error_code.hpp>

#include <array>
#include <string>

namespace visca {

struct IpTransport::Impl {
    explicit Impl(IpConfig cfg) : config(std::move(cfg)), socket(io_ctx) {}

    IpConfig config;
    boost::asio::io_context io_ctx;
    boost::asio::ip::udp::socket socket;
    boost::asio::ip::udp::endpoint remote_endpoint;
    uint32_t sequence = 0;
    bool opened = false;

    // Builds the 8-byte VISCA-over-IP header:
    //   [0:2)  payload type   (e.g. 0x0100 = command, 0x0110 = inquiry,
    //                                0x0200 = control command)
    //   [2:4)  payload length (big-endian)
    //   [4:8)  sequence number (big-endian)
    static ByteVector build_header(uint16_t payload_type, uint16_t payload_len, uint32_t seq) {
        return ByteVector{
            static_cast<uint8_t>((payload_type >> 8) & 0xFF),
            static_cast<uint8_t>(payload_type & 0xFF),
            static_cast<uint8_t>((payload_len >> 8) & 0xFF),
            static_cast<uint8_t>(payload_len & 0xFF),
            static_cast<uint8_t>((seq >> 24) & 0xFF),
            static_cast<uint8_t>((seq >> 16) & 0xFF),
            static_cast<uint8_t>((seq >> 8) & 0xFF),
            static_cast<uint8_t>(seq & 0xFF),
        };
    }

    void send_datagram(const ByteVector& packet) {
        boost::system::error_code ec;
        socket.send_to(boost::asio::buffer(packet), remote_endpoint, 0, ec);
        if (ec) {
            throw transport_error("UDP send failed: " + ec.message());
        }
    }

    // Blocking receive with timeout. Returns the full datagram, including
    // the 8-byte VISCA-over-IP header if the peer sent one.
    ByteVector receive_datagram(std::chrono::milliseconds timeout) {
        std::array<uint8_t, 2048> recv_buf{};
        boost::asio::ip::udp::endpoint sender_endpoint;
        boost::system::error_code op_ec;
        bool timed_out = false;
        std::size_t bytes = 0;

        boost::asio::steady_timer timer(io_ctx);
        timer.expires_after(timeout);
        timer.async_wait([&](const boost::system::error_code& tec) {
            if (!tec) {
                timed_out = true;
                socket.cancel();
            }
        });

        socket.async_receive_from(boost::asio::buffer(recv_buf), sender_endpoint,
            [&](const boost::system::error_code& rec, std::size_t n) {
                op_ec = rec;
                bytes = n;
                timer.cancel();
            });

        io_ctx.restart();
        io_ctx.run();

        if (timed_out) {
            throw transport_timeout("Timed out waiting for UDP response from camera");
        }
        if (op_ec) {
            throw transport_error("UDP receive failed: " + op_ec.message());
        }

        return ByteVector(recv_buf.begin(), recv_buf.begin() + bytes);
    }
};

IpTransport::IpTransport(IpConfig config) : impl_(std::make_unique<Impl>(std::move(config))) {}

IpTransport::~IpTransport() {
    if (impl_ && impl_->socket.is_open()) {
        boost::system::error_code ignored;
        impl_->socket.close(ignored);
    }
}

void IpTransport::open() {
    boost::system::error_code ec;

    boost::asio::ip::udp::resolver resolver(impl_->io_ctx);
    auto results = resolver.resolve(boost::asio::ip::udp::v4(), impl_->config.host,
                                     std::to_string(impl_->config.port), ec);
    if (ec || results.empty()) {
        throw transport_error("Failed to resolve camera host '" + impl_->config.host +
                               "': " + (ec ? ec.message() : std::string("no results")));
    }
    impl_->remote_endpoint = *results.begin();

    impl_->socket.open(boost::asio::ip::udp::v4(), ec);
    if (ec) {
        throw transport_error("Failed to open UDP socket: " + ec.message());
    }

    impl_->opened = true;
    impl_->sequence = 0;
}

void IpTransport::close() {
    if (impl_->socket.is_open()) {
        boost::system::error_code ec;
        impl_->socket.close(ec);
    }
    impl_->opened = false;
}

bool IpTransport::is_open() const { return impl_->opened && impl_->socket.is_open(); }

void IpTransport::write(const ByteVector& frame) {
    if (!impl_->opened) {
        throw transport_error("IP transport is not open");
    }

    ByteVector packet;
    if (impl_->config.encapsulate) {
        // Auto-detect command (0x01) vs. inquiry (0x09) from the VISCA
        // opcode byte so callers don't need to specify it separately.
        uint16_t type = 0x0100;
        if (frame.size() >= 2 && frame[1] == 0x09) {
            type = 0x0110;
        }
        auto header = Impl::build_header(type, static_cast<uint16_t>(frame.size()), impl_->sequence++);
        packet.reserve(header.size() + frame.size());
        packet.insert(packet.end(), header.begin(), header.end());
        packet.insert(packet.end(), frame.begin(), frame.end());
    } else {
        packet = frame;
    }

    impl_->send_datagram(packet);
}

ByteVector IpTransport::read_frame(std::chrono::milliseconds timeout) {
    auto datagram = impl_->receive_datagram(timeout);

    if (!impl_->config.encapsulate) {
        return datagram;
    }
    if (datagram.size() < 8) {
        throw transport_error("Received undersized VISCA-over-IP datagram");
    }
    return ByteVector(datagram.begin() + 8, datagram.end());
}

void IpTransport::reset_sequence_number(std::chrono::milliseconds timeout) {
    if (!impl_->config.encapsulate) {
        return; // raw mode has no sequence numbers
    }
    if (!impl_->opened) {
        throw transport_error("IP transport is not open");
    }

    constexpr uint16_t kControlCommand = 0x0200;
    const ByteVector payload = {0x01, 0x00, 0x00, 0x01};
    auto header = Impl::build_header(kControlCommand, static_cast<uint16_t>(payload.size()), 0);

    ByteVector packet;
    packet.reserve(header.size() + payload.size());
    packet.insert(packet.end(), header.begin(), header.end());
    packet.insert(packet.end(), payload.begin(), payload.end());

    impl_->send_datagram(packet);
    impl_->sequence = 0;

    // Best-effort: read the control reply, but don't fail hard if a
    // particular camera doesn't answer this one.
    try {
        impl_->receive_datagram(timeout);
    } catch (const transport_timeout&) {
        // ignore -- the reset command was still sent
    }
}

boost::asio::io_context& IpTransport::io_context() { return impl_->io_ctx; }

} // namespace visca