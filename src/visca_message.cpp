#include "../include/visca/visca_message.hpp"

namespace visca::message {

uint8_t command_header(uint8_t address) {
    return static_cast<uint8_t>(0x80 | (address & 0x0F));
}

ByteVector command(uint8_t address, const ByteVector& payload) {
    ByteVector frame;
    frame.reserve(payload.size() + 3);
    frame.push_back(command_header(address));
    frame.push_back(0x01);
    frame.insert(frame.end(), payload.begin(), payload.end());
    frame.push_back(kTerminator);
    return frame;
}

ByteVector inquiry(uint8_t address, const ByteVector& payload) {
    ByteVector frame;
    frame.reserve(payload.size() + 3);
    frame.push_back(command_header(address));
    frame.push_back(0x09);
    frame.insert(frame.end(), payload.begin(), payload.end());
    frame.push_back(kTerminator);
    return frame;
}

ByteVector raw(ByteVector bytes) {
    if (bytes.empty() || bytes.back() != kTerminator) {
        bytes.push_back(kTerminator);
    }
    return bytes;
}

ByteVector command_cancel(uint8_t address, uint8_t socket) {
    ByteVector frame;
    frame.push_back(command_header(address));
    frame.push_back(static_cast<uint8_t>(0x20 | (socket & 0x0F)));
    frame.push_back(kTerminator);
    return frame;
}

ByteVector if_clear(uint8_t address) {
    return command(address, {0x00, 0x01});
}

std::array<uint8_t, 4> encode_u16(uint16_t value) {
    return {
        static_cast<uint8_t>((value >> 12) & 0x0F),
        static_cast<uint8_t>((value >> 8) & 0x0F),
        static_cast<uint8_t>((value >> 4) & 0x0F),
        static_cast<uint8_t>(value & 0x0F),
    };
}

uint16_t decode_u16(const uint8_t* nibble_bytes) {
    return static_cast<uint16_t>(
        ((nibble_bytes[0] & 0x0F) << 12) |
        ((nibble_bytes[1] & 0x0F) << 8) |
        ((nibble_bytes[2] & 0x0F) << 4) |
        (nibble_bytes[3] & 0x0F));
}

// ---------------------------------------------------------------------------
// Power
// ---------------------------------------------------------------------------
ByteVector power_on(uint8_t address) { return command(address, {0x04, 0x00, 0x02}); }
ByteVector power_off(uint8_t address) { return command(address, {0x04, 0x00, 0x03}); }
ByteVector power_inquiry(uint8_t address) { return inquiry(address, {0x04, 0x00}); }

// ---------------------------------------------------------------------------
// Zoom
// ---------------------------------------------------------------------------
ByteVector zoom_stop(uint8_t address) { return command(address, {0x04, 0x07, 0x00}); }

ByteVector zoom_tele(uint8_t address, uint8_t speed) {
    uint8_t op = speed == 0 ? 0x02 : static_cast<uint8_t>(0x20 | (speed & 0x07));
    return command(address, {0x04, 0x07, op});
}

ByteVector zoom_wide(uint8_t address, uint8_t speed) {
    uint8_t op = speed == 0 ? 0x03 : static_cast<uint8_t>(0x30 | (speed & 0x07));
    return command(address, {0x04, 0x07, op});
}

ByteVector zoom_direct(uint8_t address, uint16_t position) {
    auto p = encode_u16(position);
    return command(address, {0x04, 0x47, p[0], p[1], p[2], p[3]});
}

ByteVector zoom_position_inquiry(uint8_t address) { return inquiry(address, {0x04, 0x47}); }

// ---------------------------------------------------------------------------
// Focus
// ---------------------------------------------------------------------------
ByteVector focus_stop(uint8_t address) { return command(address, {0x04, 0x08, 0x00}); }

ByteVector focus_far(uint8_t address, uint8_t speed) {
    uint8_t op = speed == 0 ? 0x02 : static_cast<uint8_t>(0x20 | (speed & 0x07));
    return command(address, {0x04, 0x08, op});
}

ByteVector focus_near(uint8_t address, uint8_t speed) {
    uint8_t op = speed == 0 ? 0x03 : static_cast<uint8_t>(0x30 | (speed & 0x07));
    return command(address, {0x04, 0x08, op});
}

ByteVector focus_direct(uint8_t address, uint16_t position) {
    auto p = encode_u16(position);
    return command(address, {0x04, 0x48, p[0], p[1], p[2], p[3]});
}

ByteVector focus_auto(uint8_t address) { return command(address, {0x04, 0x38, 0x02}); }
ByteVector focus_manual(uint8_t address) { return command(address, {0x04, 0x38, 0x03}); }
ByteVector focus_one_push_trigger(uint8_t address) { return command(address, {0x04, 0x18, 0x01}); }
ByteVector focus_position_inquiry(uint8_t address) { return inquiry(address, {0x04, 0x48}); }

// ---------------------------------------------------------------------------
// Pan / Tilt
// ---------------------------------------------------------------------------
ByteVector pan_tilt_drive(uint8_t address, uint8_t pan_speed, uint8_t tilt_speed,
                           PanTiltVector direction) {
    return command(address, {0x06, 0x01, pan_speed, tilt_speed, direction.pan, direction.tilt});
}

ByteVector pan_tilt_home(uint8_t address) { return command(address, {0x06, 0x04}); }
ByteVector pan_tilt_reset(uint8_t address) { return command(address, {0x06, 0x05}); }

ByteVector pan_tilt_absolute(uint8_t address, uint8_t pan_speed, uint8_t tilt_speed,
                              int16_t pan_position, int16_t tilt_position) {
    auto pp = encode_u16(static_cast<uint16_t>(pan_position));
    auto tp = encode_u16(static_cast<uint16_t>(tilt_position));
    return command(address, {0x06, 0x02, pan_speed, tilt_speed,
                              pp[0], pp[1], pp[2], pp[3],
                              tp[0], tp[1], tp[2], tp[3]});
}

ByteVector pan_tilt_relative(uint8_t address, uint8_t pan_speed, uint8_t tilt_speed,
                              int16_t pan_delta, int16_t tilt_delta) {
    auto pp = encode_u16(static_cast<uint16_t>(pan_delta));
    auto tp = encode_u16(static_cast<uint16_t>(tilt_delta));
    return command(address, {0x06, 0x03, pan_speed, tilt_speed,
                              pp[0], pp[1], pp[2], pp[3],
                              tp[0], tp[1], tp[2], tp[3]});
}

ByteVector pan_tilt_position_inquiry(uint8_t address) { return inquiry(address, {0x06, 0x12}); }

// ---------------------------------------------------------------------------
// Presets
// ---------------------------------------------------------------------------
ByteVector preset_set(uint8_t address, uint8_t preset_number) {
    return command(address, {0x04, 0x3F, 0x01, static_cast<uint8_t>(preset_number & 0x7F)});
}

ByteVector preset_recall(uint8_t address, uint8_t preset_number) {
    return command(address, {0x04, 0x3F, 0x02, static_cast<uint8_t>(preset_number & 0x7F)});
}

ByteVector preset_reset(uint8_t address, uint8_t preset_number) {
    return command(address, {0x04, 0x3F, 0x00, static_cast<uint8_t>(preset_number & 0x7F)});
}

// ---------------------------------------------------------------------------
// White balance
// ---------------------------------------------------------------------------
ByteVector white_balance_auto(uint8_t address) { return command(address, {0x04, 0x35, 0x00}); }
ByteVector white_balance_indoor(uint8_t address) { return command(address, {0x04, 0x35, 0x01}); }
ByteVector white_balance_outdoor(uint8_t address) { return command(address, {0x04, 0x35, 0x02}); }
ByteVector white_balance_one_push(uint8_t address) { return command(address, {0x04, 0x35, 0x03}); }
ByteVector white_balance_atw(uint8_t address) { return command(address, {0x04, 0x35, 0x04}); }
ByteVector white_balance_manual(uint8_t address) { return command(address, {0x04, 0x35, 0x05}); }
ByteVector white_balance_one_push_trigger(uint8_t address) { return command(address, {0x04, 0x10, 0x05}); }

// ---------------------------------------------------------------------------
// Exposure mode
// ---------------------------------------------------------------------------
ByteVector exposure_full_auto(uint8_t address) { return command(address, {0x04, 0x39, 0x00}); }
ByteVector exposure_manual(uint8_t address) { return command(address, {0x04, 0x39, 0x03}); }
ByteVector exposure_shutter_priority(uint8_t address) { return command(address, {0x04, 0x39, 0x0A}); }
ByteVector exposure_iris_priority(uint8_t address) { return command(address, {0x04, 0x39, 0x0B}); }
ByteVector exposure_bright(uint8_t address) { return command(address, {0x04, 0x39, 0x0D}); }

// ---------------------------------------------------------------------------
// Iris
// ---------------------------------------------------------------------------
ByteVector iris_up(uint8_t address) { return command(address, {0x04, 0x0B, 0x02}); }
ByteVector iris_down(uint8_t address) { return command(address, {0x04, 0x0B, 0x03}); }

ByteVector iris_direct(uint8_t address, uint16_t value) {
    auto p = encode_u16(value);
    return command(address, {0x04, 0x4B, p[0], p[1], p[2], p[3]});
}

ByteVector iris_inquiry(uint8_t address) { return inquiry(address, {0x04, 0x4B}); }

// ---------------------------------------------------------------------------
// Gain
// ---------------------------------------------------------------------------
ByteVector gain_up(uint8_t address) { return command(address, {0x04, 0x0C, 0x02}); }
ByteVector gain_down(uint8_t address) { return command(address, {0x04, 0x0C, 0x03}); }

ByteVector gain_direct(uint8_t address, uint16_t value) {
    auto p = encode_u16(value);
    return command(address, {0x04, 0x4C, p[0], p[1], p[2], p[3]});
}

ByteVector gain_inquiry(uint8_t address) { return inquiry(address, {0x04, 0x4C}); }

// ---------------------------------------------------------------------------
// Backlight compensation
// ---------------------------------------------------------------------------
ByteVector backlight_compensation_on(uint8_t address) { return command(address, {0x04, 0x33, 0x02}); }
ByteVector backlight_compensation_off(uint8_t address) { return command(address, {0x04, 0x33, 0x03}); }

} // namespace visca::message