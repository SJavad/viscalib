#pragma once

#include "export.hpp"
#include "transport.hpp"

#include <boost/asio/serial_port.hpp>

#include <memory>
#include <string>

namespace visca {

struct SerialConfig {
    // e.g. "COM3" on Windows, "/dev/ttyUSB0" on Linux.
    std::string port;

    // VISCA's documented default is 9600 8N1; some cameras also support
    // 19200/38400. Check your camera's manual before changing this.
    unsigned int baud_rate = 9600;

    boost::asio::serial_port_base::character_size character_size{8};
    boost::asio::serial_port_base::parity parity{boost::asio::serial_port_base::parity::none};
    boost::asio::serial_port_base::stop_bits stop_bits{boost::asio::serial_port_base::stop_bits::one};
    boost::asio::serial_port_base::flow_control flow_control{
        boost::asio::serial_port_base::flow_control::none};
};

class VISCALIB_API SerialTransport final : public ITransport {
public:
    explicit SerialTransport(SerialConfig config);
    ~SerialTransport() override;

    SerialTransport(const SerialTransport&) = delete;
    SerialTransport& operator=(const SerialTransport&) = delete;

    void open() override;
    void close() override;
    bool is_open() const override;

    void write(const ByteVector& frame) override;
    ByteVector read_frame(std::chrono::milliseconds timeout) override;

    boost::asio::io_context& io_context() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace visca