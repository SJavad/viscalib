#pragma once

#include "visca/export.hpp"
#include "visca/transport.hpp"
#include "visca/visca_types.hpp"

#include <chrono>
#include <memory>
#include <utility>

namespace visca {

// Camera ties a transport (SerialTransport or IpTransport) to a specific
// VISCA device address and provides convenience methods for the commands
// most people need, handling ACK/Completion/Error parsing for you.
//
// For anything not covered by the named methods, use send_command()/
// send_inquiry() directly with the payload bytes from your camera's VISCA
// command list.
class VISCALIB_API Camera {
public:
    // `address` is the VISCA device address, 1-7 (7 is broadcast on some
    // daisy-chained serial setups; use 1 for a single directly-connected
    // camera, which is the overwhelmingly common case).
    explicit Camera(std::shared_ptr<ITransport> transport, uint8_t address = 1,
                     std::chrono::milliseconds timeout = std::chrono::milliseconds(1500));

    void connect();
    void disconnect();
    bool is_connected() const;

    // ---- Power ----
    void power_on();
    void power_off();
    bool get_power_state(); // true = on

    // ---- Zoom ----
    void zoom_stop();
    void zoom_tele(uint8_t speed = 0);
    void zoom_wide(uint8_t speed = 0);
    void zoom_direct(uint16_t position);
    uint16_t get_zoom_position();

    // ---- Focus ----
    void focus_stop();
    void focus_far(uint8_t speed = 0);
    void focus_near(uint8_t speed = 0);
    void focus_direct(uint16_t position);
    void focus_auto();
    void focus_manual();
    void focus_one_push_trigger();
    uint16_t get_focus_position();

    // ---- Pan / Tilt ----
    void pan_tilt(uint8_t pan_speed, uint8_t tilt_speed, PanTiltVector direction);
    void pan_tilt_stop();
    void pan_tilt_home();
    void pan_tilt_reset();
    void pan_tilt_absolute(uint8_t pan_speed, uint8_t tilt_speed, int16_t pan_pos, int16_t tilt_pos);
    void pan_tilt_relative(uint8_t pan_speed, uint8_t tilt_speed, int16_t pan_delta, int16_t tilt_delta);
    std::pair<int16_t, int16_t> get_pan_tilt_position();

    // ---- Presets ----
    void preset_set(uint8_t preset_number);
    void preset_recall(uint8_t preset_number);
    void preset_reset(uint8_t preset_number);

    // ---- White balance ----
    void white_balance_auto();
    void white_balance_indoor();
    void white_balance_outdoor();
    void white_balance_one_push();
    void white_balance_atw();
    void white_balance_manual();
    void white_balance_one_push_trigger();

    // ---- Exposure ----
    void exposure_full_auto();
    void exposure_manual();
    void exposure_shutter_priority();
    void exposure_iris_priority();
    void exposure_bright();

    // ---- Iris / Gain / Backlight compensation ----
    void iris_up();
    void iris_down();
    void iris_direct(uint16_t value);
    uint16_t get_iris();

    void gain_up();
    void gain_down();
    void gain_direct(uint16_t value);
    uint16_t get_gain();

    void backlight_compensation(bool enabled);

    // ---- Escape hatch ----
    // `payload` is the command bytes after the address header and after the
    // leading 0x01/0x09, e.g. {0x04, 0x07, 0x02} for CAM_Zoom Tele.
    // Throws visca_error if the camera replies with an error.
    ViscaResponse send_command(const ByteVector& payload);
    ByteVector send_inquiry(const ByteVector& payload);

    uint8_t address() const { return address_; }
    ITransport& transport() { return *transport_; }

private:
    std::shared_ptr<ITransport> transport_;
    uint8_t address_;
    std::chrono::milliseconds timeout_;

    ViscaResponse read_and_parse();
    ViscaResponse execute(const ByteVector& frame); // write + wait for Ack/Completion, throws on Error
    ByteVector query(const ByteVector& frame);       // write + wait for reply data, throws on Error
};

} // namespace visca