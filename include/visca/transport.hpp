#pragma once

#include "export.hpp"
#include "visca_types.hpp"

#include <boost/asio/io_context.hpp>

#include <chrono>

namespace visca {

// ITransport abstracts a byte-level channel that carries complete VISCA
// frames (a frame = 1 or more header bytes, payload, and a single 0xFF
// terminator). Both SerialTransport and IpTransport implement this so that
// Camera can drive either one identically.
//
// I/O here is intentionally synchronous/blocking with a timeout, since that
// is what almost every VISCA use case needs (send a command, wait briefly
// for ACK/completion). The underlying boost::asio::io_context is reachable
// via io_context() if you want to build async or multi-camera event-driven
// code on top.
class VISCALIB_API ITransport {
public:
    virtual ~ITransport() = default;

    virtual void open() = 0;
    virtual void close() = 0;
    virtual bool is_open() const = 0;

    // Writes one complete, already-framed VISCA message (as produced by
    // visca::message::command()/inquiry()/raw()). Throws transport_error
    // on failure.
    virtual void write(const ByteVector& frame) = 0;

    // Blocks until one complete VISCA frame has been received (terminated
    // by 0xFF) or the timeout elapses. Throws transport_timeout on timeout,
    // transport_error on any other I/O failure.
    virtual ByteVector read_frame(std::chrono::milliseconds timeout) = 0;

    // Access to the underlying io_context, for advanced/async use.
    virtual boost::asio::io_context& io_context() = 0;
};

} // namespace visca