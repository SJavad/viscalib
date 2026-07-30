#include "../include/visca/serial_transport.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/write.hpp>

#include <istream>

namespace visca {

// Matches as soon as a 0xFF terminator byte is seen, which is how every
// VISCA frame ends. Used with boost::asio::async_read_until. Deliberately
// not in an anonymous namespace, so its qualified name (visca::MatchTerminator)
// is unambiguous where it's specialized for boost::asio below; it's still
// only ever used within this translation unit.
struct MatchTerminator {
    template <typename Iterator>
    std::pair<Iterator, bool> operator()(Iterator begin, Iterator end) const {
        Iterator it = begin;
        while (it != end) {
            if (static_cast<uint8_t>(*it) == 0xFF) {
                return {++it, true};
            }
            ++it;
        }
        return {end, false};
    }
};

} // namespace visca

namespace boost::asio {
template <>
struct is_match_condition<visca::MatchTerminator> : public std::true_type {};
} // namespace boost::asio

namespace visca {

struct SerialTransport::Impl {
    explicit Impl(SerialConfig cfg) : config(std::move(cfg)), port(io_ctx) {}

    SerialConfig config;
    boost::asio::io_context io_ctx;
    boost::asio::serial_port port;
    boost::asio::streambuf buffer;
};

SerialTransport::SerialTransport(SerialConfig config)
    : impl_(std::make_unique<Impl>(std::move(config))) {}

SerialTransport::~SerialTransport() {
    if (impl_ && impl_->port.is_open()) {
        boost::system::error_code ignored;
        impl_->port.close(ignored);
    }
}

void SerialTransport::open() {
    boost::system::error_code ec;
    impl_->port.open(impl_->config.port, ec);
    if (ec) {
        throw transport_error("Failed to open serial port '" + impl_->config.port +
                               "': " + ec.message());
    }

    impl_->port.set_option(boost::asio::serial_port_base::baud_rate(impl_->config.baud_rate));
    impl_->port.set_option(impl_->config.character_size);
    impl_->port.set_option(impl_->config.parity);
    impl_->port.set_option(impl_->config.stop_bits);
    impl_->port.set_option(impl_->config.flow_control);
}

void SerialTransport::close() {
    if (impl_->port.is_open()) {
        boost::system::error_code ec;
        impl_->port.close(ec);
    }
}

bool SerialTransport::is_open() const { return impl_->port.is_open(); }

void SerialTransport::write(const ByteVector& frame) {
    boost::system::error_code ec;
    boost::asio::write(impl_->port, boost::asio::buffer(frame), ec);
    if (ec) {
        throw transport_error("Serial write failed: " + ec.message());
    }
}

ByteVector SerialTransport::read_frame(std::chrono::milliseconds timeout) {
    if (!impl_->port.is_open()) {
        throw transport_error("Serial port is not open");
    }

    boost::system::error_code op_ec;
    bool timed_out = false;
    std::size_t bytes_transferred = 0;

    boost::asio::steady_timer timer(impl_->io_ctx);
    timer.expires_after(timeout);
    timer.async_wait([&](const boost::system::error_code& tec) {
        if (!tec) {
            timed_out = true;
            impl_->port.cancel();
        }
    });

    boost::asio::async_read_until(impl_->port, impl_->buffer, MatchTerminator{},
        [&](const boost::system::error_code& rec, std::size_t n) {
            op_ec = rec;
            bytes_transferred = n;
            timer.cancel();
        });

    impl_->io_ctx.restart();
    impl_->io_ctx.run();

    if (timed_out) {
        throw transport_timeout("Timed out waiting for serial response");
    }
    if (op_ec) {
        throw transport_error("Serial read failed: " + op_ec.message());
    }

    ByteVector result(bytes_transferred);
    std::istream is(&impl_->buffer);
    is.read(reinterpret_cast<char*>(result.data()), static_cast<std::streamsize>(bytes_transferred));
    return result;
}

boost::asio::io_context& SerialTransport::io_context() { return impl_->io_ctx; }

} // namespace visca