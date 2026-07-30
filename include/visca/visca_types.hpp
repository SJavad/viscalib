/// \file visca_types.hpp
/// \brief Core VISCA types: pan/tilt direction vectors, reply classification,
///        and the exception types used throughout viscalib.
#pragma once

#include "visca/export.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace visca {

/// A byte buffer, used everywhere in viscalib for raw VISCA frames and
/// message payloads.
using ByteVector = std::vector<uint8_t>;

/// \brief A pan/tilt direction pair, as used by `CAM_PanTiltDrive`
///        (`8x 01 06 01 VV WW pan tilt FF`).
///
/// `pan` is `0x01` for left, `0x02` for right, `0x03` to leave the pan axis
/// stopped. `tilt` is `0x01` for up, `0x02` for down, `0x03` to leave the
/// tilt axis stopped. See the #visca::pan_tilt namespace for ready-made
/// combinations.
struct PanTiltVector {
    uint8_t pan;
    uint8_t tilt;
};

/// Ready-made #PanTiltVector combinations for `CAM_PanTiltDrive`.
namespace pan_tilt {
    inline constexpr PanTiltVector Up        { 0x03, 0x01 }; ///< Tilt up, pan axis stopped.
    inline constexpr PanTiltVector Down      { 0x03, 0x02 }; ///< Tilt down, pan axis stopped.
    inline constexpr PanTiltVector Left      { 0x01, 0x03 }; ///< Pan left, tilt axis stopped.
    inline constexpr PanTiltVector Right     { 0x02, 0x03 }; ///< Pan right, tilt axis stopped.
    inline constexpr PanTiltVector UpLeft    { 0x01, 0x01 }; ///< Diagonal: up and left.
    inline constexpr PanTiltVector UpRight   { 0x02, 0x01 }; ///< Diagonal: up and right.
    inline constexpr PanTiltVector DownLeft  { 0x01, 0x02 }; ///< Diagonal: down and left.
    inline constexpr PanTiltVector DownRight { 0x02, 0x02 }; ///< Diagonal: down and right.
    inline constexpr PanTiltVector Stop      { 0x03, 0x03 }; ///< Stop both axes.
} // namespace pan_tilt

/// \brief Classification of a parsed VISCA reply, based on the type nibble
///        of the reply header's second byte (`z0 [4|5|6]y ... FF`).
enum class ReplyType {
    Ack,        ///< `0x4` -- command accepted, execution still pending.
    Completion, ///< `0x5` -- command finished; carries inquiry data if any.
    Error,      ///< `0x6` -- command failed; see ViscaResponse::error_code.
    Unknown,    ///< Reply did not match any known type nibble.
};

/// A parsed VISCA reply frame.
struct ViscaResponse {
    ReplyType type = ReplyType::Unknown;
    uint8_t socket = 0;       ///< VISCA socket number (1 or 2) the reply refers to.
    uint8_t error_code = 0;   ///< Valid only when `type == ReplyType::Error`.
    ByteVector data;          ///< Inquiry payload bytes, when present.
};

/// \brief Returns a human-readable description for a VISCA error byte.
/// \param code The error byte from an error reply (`z0 6y ZZ FF`, `ZZ` here).
/// \return A short description, e.g. `"Syntax error"`, or a generic
///         `"Unknown VISCA error (0xNN)"` for codes not in the common table.
VISCALIB_API std::string error_code_to_string(uint8_t code);

/// \brief Thrown when the camera itself returns a VISCA error reply
///        (`z0 6y ZZ FF`).
///
/// Use code() to get the raw error byte for programmatic handling, or
/// what() for a human-readable message.
class VISCALIB_API visca_error : public std::runtime_error {
public:
    /// \param message Human-readable error description.
    /// \param code    The raw VISCA error byte (see error_code_to_string()).
    explicit visca_error(const std::string& message, uint8_t code = 0)
        : std::runtime_error(message), error_code_(code) {}

    /// \return The raw VISCA error byte from the camera's error reply.
    uint8_t code() const noexcept { return error_code_; }

private:
    uint8_t error_code_;
};

/// \brief Thrown for transport-level failures: a serial port or socket I/O
///        error, a port that couldn't be opened, malformed data, etc.
class VISCALIB_API transport_error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// \brief Thrown when a read does not complete within the caller-specified
///        timeout. A subclass of transport_error, so `catch (transport_error&)`
///        alone still catches this.
class VISCALIB_API transport_timeout : public transport_error {
public:
    using transport_error::transport_error;
};

} // namespace visca
