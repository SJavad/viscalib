#pragma once

#include "export.hpp"
#include "transport.hpp"

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>

namespace visca {

struct IpConfig {
    std::string host;          // camera IP address or hostname
    uint16_t port = 52381;     // standard VISCA-over-IP UDP port

    // Sony/BirdDog/Avonic-style "VISCA over IP" wraps every VISCA frame in
    // an 8-byte header (payload type + length + sequence number). Some
    // simpler devices instead expect "raw" VISCA bytes straight over UDP
    // with no such header. Leave this true unless your camera's manual
    // says otherwise.
    bool encapsulate = true;

    // How long to wait for the UDP socket to be considered "connected"
    // (name resolution + endpoint setup). This is not a network round trip.
    std::chrono::milliseconds resolve_timeout{2000};
};

class VISCALIB_API IpTransport final : public ITransport {
public:
    explicit IpTransport(IpConfig config);
    ~IpTransport() override;

    IpTransport(const IpTransport&) = delete;
    IpTransport& operator=(const IpTransport&) = delete;

    void open() override;
    void close() override;
    bool is_open() const override;

    // `frame` is a standard VISCA frame (header..terminator), exactly as
    // produced by visca::message. If encapsulate == true, this wraps it in
    // the 8-byte VISCA-over-IP header automatically (auto-detecting
    // command vs. inquiry from the payload's opcode byte).
    void write(const ByteVector& frame) override;

    // Returns the de-encapsulated VISCA frame (header..terminator), so
    // response parsing is identical between SerialTransport and IpTransport.
    ByteVector read_frame(std::chrono::milliseconds timeout) override;

    boost::asio::io_context& io_context() override;

    // Sends the VISCA-over-IP control command that resets the peer's
    // sequence-number counter to 0. Most implementations expect this once,
    // right after opening the socket, before any other command. No-op when
    // encapsulate == false (raw mode has no sequence numbers).
    void reset_sequence_number(std::chrono::milliseconds timeout = std::chrono::milliseconds(1500));

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace visca