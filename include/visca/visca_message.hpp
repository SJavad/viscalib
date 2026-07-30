#pragma once

#include "visca/export.hpp"
#include "visca/visca_types.hpp"

#include <array>
#include <cstdint>
#include <initializer_list>
#include <utility>

// Byte-level VISCA frame construction and parsing helpers.
//
// A VISCA frame looks like:  [header][payload bytes...][0xFF]
// where header = 0x80 | camera_address for commands/inquiries sent by the
// controller (address 1-7; 8 = broadcast).
//
// Every function here returns/consumes a *complete* frame (header through
// terminator) so it can be handed straight to ITransport::write(), and
// ITransport::read_frame() returns frames in the same shape for parsing.
//
// This header intentionally exposes command()/inquiry()/raw() as a generic
// escape hatch: the convenience wrappers below cover the commands most
// people need (power, zoom, focus, pan/tilt, presets), but VISCA is a big
// protocol with per-model extensions (white balance, iris, gain, backlight
// compensation, PTZ trace, etc). For anything not wrapped here, look up the
// bytes in your camera's VISCA command list PDF and pass them to command()
// or inquiry() directly -- no need to touch the framing/checksum logic.
namespace visca::message {

// ---------------------------------------------------------------------------
// Low-level framing
// ---------------------------------------------------------------------------

constexpr uint8_t kTerminator = 0xFF;
constexpr uint8_t kBroadcastAddress = 8;

// Header byte for a command/inquiry sent TO camera `address` (1-7, or
// kBroadcastAddress for broadcast).
VISCALIB_API uint8_t command_header(uint8_t address);

// Builds a full command frame: header, 0x01, payload..., terminator.
// `payload` is everything after the "01" command-group byte, e.g. for
// CAM_Zoom Tele (81 01 04 07 02 FF) pass payload = {0x04, 0x07, 0x02}.
VISCALIB_API ByteVector command(uint8_t address, const ByteVector& payload);

// Builds a full inquiry frame: header, 0x09, payload..., terminator.
VISCALIB_API ByteVector inquiry(uint8_t address, const ByteVector& payload);

// Wraps already-complete raw bytes into a frame, appending the 0xFF
// terminator if the caller didn't include one. Use this if you want full
// manual control over every byte, including the header.
VISCALIB_API ByteVector raw(ByteVector bytes);

// Cancels whatever command is executing in the given socket (1 or 2).
VISCALIB_API ByteVector command_cancel(uint8_t address, uint8_t socket);

// IF_Clear: clears the command buffer of all sockets. Broadcast per spec.
VISCALIB_API ByteVector if_clear(uint8_t address = kBroadcastAddress);

// ---------------------------------------------------------------------------
// 16-bit position encode/decode (used by zoom/focus/pan/tilt direct & inquiry)
// Each nibble of the value is stored right-justified in its own byte, e.g.
// 0x1234 -> {0x01, 0x02, 0x03, 0x04}.
// ---------------------------------------------------------------------------
VISCALIB_API std::array<uint8_t, 4> encode_u16(uint16_t value);
VISCALIB_API uint16_t decode_u16(const uint8_t* nibble_bytes);

// ---------------------------------------------------------------------------
// Power
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector power_on(uint8_t address = 1);
VISCALIB_API ByteVector power_off(uint8_t address = 1);
VISCALIB_API ByteVector power_inquiry(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Zoom
// ---------------------------------------------------------------------------
// speed: 0 = standard/fixed speed, 2-7 = variable speed (camera dependent).
VISCALIB_API ByteVector zoom_stop(uint8_t address = 1);
VISCALIB_API ByteVector zoom_tele(uint8_t address = 1, uint8_t speed = 0);
VISCALIB_API ByteVector zoom_wide(uint8_t address = 1, uint8_t speed = 0);
VISCALIB_API ByteVector zoom_direct(uint8_t address, uint16_t position);
VISCALIB_API ByteVector zoom_position_inquiry(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Focus
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector focus_stop(uint8_t address = 1);
VISCALIB_API ByteVector focus_far(uint8_t address = 1, uint8_t speed = 0);
VISCALIB_API ByteVector focus_near(uint8_t address = 1, uint8_t speed = 0);
VISCALIB_API ByteVector focus_direct(uint8_t address, uint16_t position);
VISCALIB_API ByteVector focus_auto(uint8_t address = 1);
VISCALIB_API ByteVector focus_manual(uint8_t address = 1);
VISCALIB_API ByteVector focus_one_push_trigger(uint8_t address = 1);
VISCALIB_API ByteVector focus_position_inquiry(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Pan / Tilt
// ---------------------------------------------------------------------------
// pan_speed: 0x01-0x18, tilt_speed: 0x01-0x14 (camera dependent max).
VISCALIB_API ByteVector pan_tilt_drive(uint8_t address, uint8_t pan_speed,
                                        uint8_t tilt_speed, PanTiltVector direction);
VISCALIB_API ByteVector pan_tilt_home(uint8_t address = 1);
VISCALIB_API ByteVector pan_tilt_reset(uint8_t address = 1);
VISCALIB_API ByteVector pan_tilt_absolute(uint8_t address, uint8_t pan_speed, uint8_t tilt_speed,
                                           int16_t pan_position, int16_t tilt_position);
VISCALIB_API ByteVector pan_tilt_relative(uint8_t address, uint8_t pan_speed, uint8_t tilt_speed,
                                           int16_t pan_delta, int16_t tilt_delta);
VISCALIB_API ByteVector pan_tilt_position_inquiry(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Presets (memory numbers 0-127, camera dependent range)
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector preset_set(uint8_t address, uint8_t preset_number);
VISCALIB_API ByteVector preset_recall(uint8_t address, uint8_t preset_number);
VISCALIB_API ByteVector preset_reset(uint8_t address, uint8_t preset_number);

// ---------------------------------------------------------------------------
// White balance (CAM_WB, opcode 0x35)
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector white_balance_auto(uint8_t address = 1);
VISCALIB_API ByteVector white_balance_indoor(uint8_t address = 1);
VISCALIB_API ByteVector white_balance_outdoor(uint8_t address = 1);
VISCALIB_API ByteVector white_balance_one_push(uint8_t address = 1);
VISCALIB_API ByteVector white_balance_atw(uint8_t address = 1);
VISCALIB_API ByteVector white_balance_manual(uint8_t address = 1);
VISCALIB_API ByteVector white_balance_one_push_trigger(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Exposure mode (CAM_AE, opcode 0x39)
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector exposure_full_auto(uint8_t address = 1);
VISCALIB_API ByteVector exposure_manual(uint8_t address = 1);
VISCALIB_API ByteVector exposure_shutter_priority(uint8_t address = 1);
VISCALIB_API ByteVector exposure_iris_priority(uint8_t address = 1);
VISCALIB_API ByteVector exposure_bright(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Iris (CAM_Iris, opcode 0x0B / direct 0x4B). Values are camera-dependent,
// typically 0-16 or so "f-stop steps" rather than a raw f-number.
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector iris_up(uint8_t address = 1);
VISCALIB_API ByteVector iris_down(uint8_t address = 1);
VISCALIB_API ByteVector iris_direct(uint8_t address, uint16_t value);
VISCALIB_API ByteVector iris_inquiry(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Gain (CAM_Gain, opcode 0x0C / direct 0x4C). Values are camera-dependent,
// typically 0-15/0-30 dB steps.
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector gain_up(uint8_t address = 1);
VISCALIB_API ByteVector gain_down(uint8_t address = 1);
VISCALIB_API ByteVector gain_direct(uint8_t address, uint16_t value);
VISCALIB_API ByteVector gain_inquiry(uint8_t address = 1);

// ---------------------------------------------------------------------------
// Backlight compensation (CAM_BackLight, opcode 0x33)
// ---------------------------------------------------------------------------
VISCALIB_API ByteVector backlight_compensation_on(uint8_t address = 1);
VISCALIB_API ByteVector backlight_compensation_off(uint8_t address = 1);

} // namespace visca::message