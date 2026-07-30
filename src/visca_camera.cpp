#include "../include/visca/visca_camera.hpp"
#include "../include/visca/visca_message.hpp"

namespace visca {

Camera::Camera(std::shared_ptr<ITransport> transport, uint8_t address,
               std::chrono::milliseconds timeout)
    : transport_(std::move(transport)), address_(address), timeout_(timeout) {}

void Camera::connect() { transport_->open(); }
void Camera::disconnect() { transport_->close(); }
bool Camera::is_connected() const { return transport_->is_open(); }

ViscaResponse Camera::read_and_parse() {
    auto frame = transport_->read_frame(timeout_);

    if (frame.size() < 3) {
        throw transport_error("Received malformed VISCA frame (too short)");
    }

    ViscaResponse resp;
    const uint8_t byte1 = frame[1];
    const uint8_t type_nibble = (byte1 >> 4) & 0x0F;
    resp.socket = byte1 & 0x0F;

    switch (type_nibble) {
        case 0x4:
            resp.type = ReplyType::Ack;
            break;
        case 0x5:
            resp.type = ReplyType::Completion;
            // Anything between the type byte and the terminator is inquiry
            // reply data. Pure command completions have none.
            if (frame.size() > 3) {
                resp.data.assign(frame.begin() + 2, frame.end() - 1);
            }
            break;
        case 0x6:
            resp.type = ReplyType::Error;
            resp.error_code = frame.size() > 2 ? frame[2] : 0;
            break;
        default:
            resp.type = ReplyType::Unknown;
            break;
    }
    return resp;
}

ViscaResponse Camera::execute(const ByteVector& frame) {
    transport_->write(frame);

    ViscaResponse resp = read_and_parse();
    if (resp.type == ReplyType::Error) {
        throw visca_error("Camera returned an error: " + error_code_to_string(resp.error_code),
                           resp.error_code);
    }
    if (resp.type == ReplyType::Ack) {
        // Some cameras answer immediately with Completion and skip the Ack;
        // others send Ack then Completion. Wait for the second reply only
        // if we got an Ack first.
        resp = read_and_parse();
        if (resp.type == ReplyType::Error) {
            throw visca_error("Camera returned an error: " + error_code_to_string(resp.error_code),
                               resp.error_code);
        }
    }
    return resp;
}

ByteVector Camera::query(const ByteVector& frame) {
    transport_->write(frame);
    ViscaResponse resp = read_and_parse();
    if (resp.type == ReplyType::Error) {
        throw visca_error("Camera returned an error: " + error_code_to_string(resp.error_code),
                           resp.error_code);
    }
    return resp.data;
}

ViscaResponse Camera::send_command(const ByteVector& payload) {
    return execute(message::command(address_, payload));
}

ByteVector Camera::send_inquiry(const ByteVector& payload) {
    return query(message::inquiry(address_, payload));
}

// ---- Power ----
void Camera::power_on() { execute(message::power_on(address_)); }
void Camera::power_off() { execute(message::power_off(address_)); }

bool Camera::get_power_state() {
    auto data = query(message::power_inquiry(address_));
    if (data.empty()) {
        throw transport_error("Power inquiry returned no data");
    }
    return data[0] == 0x02;
}

// ---- Zoom ----
void Camera::zoom_stop() { execute(message::zoom_stop(address_)); }
void Camera::zoom_tele(uint8_t speed) { execute(message::zoom_tele(address_, speed)); }
void Camera::zoom_wide(uint8_t speed) { execute(message::zoom_wide(address_, speed)); }
void Camera::zoom_direct(uint16_t position) { execute(message::zoom_direct(address_, position)); }

uint16_t Camera::get_zoom_position() {
    auto data = query(message::zoom_position_inquiry(address_));
    if (data.size() < 4) {
        throw transport_error("Zoom position inquiry returned unexpected data length");
    }
    return message::decode_u16(data.data());
}

// ---- Focus ----
void Camera::focus_stop() { execute(message::focus_stop(address_)); }
void Camera::focus_far(uint8_t speed) { execute(message::focus_far(address_, speed)); }
void Camera::focus_near(uint8_t speed) { execute(message::focus_near(address_, speed)); }
void Camera::focus_direct(uint16_t position) { execute(message::focus_direct(address_, position)); }
void Camera::focus_auto() { execute(message::focus_auto(address_)); }
void Camera::focus_manual() { execute(message::focus_manual(address_)); }
void Camera::focus_one_push_trigger() { execute(message::focus_one_push_trigger(address_)); }

uint16_t Camera::get_focus_position() {
    auto data = query(message::focus_position_inquiry(address_));
    if (data.size() < 4) {
        throw transport_error("Focus position inquiry returned unexpected data length");
    }
    return message::decode_u16(data.data());
}

// ---- Pan / Tilt ----
void Camera::pan_tilt(uint8_t pan_speed, uint8_t tilt_speed, PanTiltVector direction) {
    execute(message::pan_tilt_drive(address_, pan_speed, tilt_speed, direction));
}

void Camera::pan_tilt_stop() { execute(message::pan_tilt_drive(address_, 0x01, 0x01, pan_tilt::Stop)); }
void Camera::pan_tilt_home() { execute(message::pan_tilt_home(address_)); }
void Camera::pan_tilt_reset() { execute(message::pan_tilt_reset(address_)); }

void Camera::pan_tilt_absolute(uint8_t pan_speed, uint8_t tilt_speed, int16_t pan_pos, int16_t tilt_pos) {
    execute(message::pan_tilt_absolute(address_, pan_speed, tilt_speed, pan_pos, tilt_pos));
}

void Camera::pan_tilt_relative(uint8_t pan_speed, uint8_t tilt_speed, int16_t pan_delta, int16_t tilt_delta) {
    execute(message::pan_tilt_relative(address_, pan_speed, tilt_speed, pan_delta, tilt_delta));
}

std::pair<int16_t, int16_t> Camera::get_pan_tilt_position() {
    auto data = query(message::pan_tilt_position_inquiry(address_));
    if (data.size() < 8) {
        throw transport_error("Pan/tilt position inquiry returned unexpected data length");
    }
    uint16_t pan_raw = message::decode_u16(data.data());
    uint16_t tilt_raw = message::decode_u16(data.data() + 4);
    return {static_cast<int16_t>(pan_raw), static_cast<int16_t>(tilt_raw)};
}

// ---- Presets ----
void Camera::preset_set(uint8_t preset_number) { execute(message::preset_set(address_, preset_number)); }
void Camera::preset_recall(uint8_t preset_number) { execute(message::preset_recall(address_, preset_number)); }
void Camera::preset_reset(uint8_t preset_number) { execute(message::preset_reset(address_, preset_number)); }

// ---- White balance ----
void Camera::white_balance_auto() { execute(message::white_balance_auto(address_)); }
void Camera::white_balance_indoor() { execute(message::white_balance_indoor(address_)); }
void Camera::white_balance_outdoor() { execute(message::white_balance_outdoor(address_)); }
void Camera::white_balance_one_push() { execute(message::white_balance_one_push(address_)); }
void Camera::white_balance_atw() { execute(message::white_balance_atw(address_)); }
void Camera::white_balance_manual() { execute(message::white_balance_manual(address_)); }
void Camera::white_balance_one_push_trigger() { execute(message::white_balance_one_push_trigger(address_)); }

// ---- Exposure ----
void Camera::exposure_full_auto() { execute(message::exposure_full_auto(address_)); }
void Camera::exposure_manual() { execute(message::exposure_manual(address_)); }
void Camera::exposure_shutter_priority() { execute(message::exposure_shutter_priority(address_)); }
void Camera::exposure_iris_priority() { execute(message::exposure_iris_priority(address_)); }
void Camera::exposure_bright() { execute(message::exposure_bright(address_)); }

// ---- Iris / Gain / Backlight compensation ----
void Camera::iris_up() { execute(message::iris_up(address_)); }
void Camera::iris_down() { execute(message::iris_down(address_)); }
void Camera::iris_direct(uint16_t value) { execute(message::iris_direct(address_, value)); }

uint16_t Camera::get_iris() {
    auto data = query(message::iris_inquiry(address_));
    if (data.size() < 4) {
        throw transport_error("Iris inquiry returned unexpected data length");
    }
    return message::decode_u16(data.data());
}

void Camera::gain_up() { execute(message::gain_up(address_)); }
void Camera::gain_down() { execute(message::gain_down(address_)); }
void Camera::gain_direct(uint16_t value) { execute(message::gain_direct(address_, value)); }

uint16_t Camera::get_gain() {
    auto data = query(message::gain_inquiry(address_));
    if (data.size() < 4) {
        throw transport_error("Gain inquiry returned unexpected data length");
    }
    return message::decode_u16(data.data());
}

void Camera::backlight_compensation(bool enabled) {
    execute(enabled ? message::backlight_compensation_on(address_)
                     : message::backlight_compensation_off(address_));
}

} // namespace visca