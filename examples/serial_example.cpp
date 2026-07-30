// Example: control a Sony VISCA camera over a serial (RS-232/RS-422) link.
//
// Build & run:
//   cmake --build . --target viscalib_serial_example
//   ./viscalib_serial_example        (edit the port name below first)

// #include <visca/visca.hpp>

#include <visca/visca.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    visca::SerialConfig config;
    config.port = "/dev/ttyUSB0";   // Windows: e.g. "COM3"
    config.baud_rate = 115200;        // VISCA default; check your camera's manual

    auto transport = std::make_shared<visca::SerialTransport>(config);
    visca::Camera camera(transport, /*address=*/1);

    try {
        camera.connect();

        std::cout << "Powering camera on...\n";
        camera.power_on();
        std::this_thread::sleep_for(std::chrono::seconds(3)); // cameras need a moment to boot

        std::cout << "Zooming in...\n";
        camera.zoom_tele(4);
        std::this_thread::sleep_for(std::chrono::seconds(1));
        camera.zoom_stop();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        camera.focus_manual();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        camera.focus_far(4);

        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        std::cout << "Zoom position: " << camera.get_zoom_position() << "\n";
        
        camera.power_off();
        
        camera.disconnect();
        // std::cout << "Switching to autofocus and triggering a one-push focus...\n";
        // camera.focus_auto();
        // camera.focus_one_push_trigger();

        // std::cout << "Panning right for 1 second...\n";
        // camera.pan_tilt(0x08, 0x08, visca::pan_tilt::Right);
        // std::this_thread::sleep_for(std::chrono::seconds(1));
        // camera.pan_tilt_stop();

        // std::cout << "Recalling preset 0...\n";
        // camera.preset_recall(0);


    } catch (const visca::visca_error& e) {
        std::cerr << "VISCA error (code 0x" << std::hex << static_cast<int>(e.code())
                   << std::dec << "): " << e.what() << "\n";
        return 1;
    } catch (const visca::transport_timeout& e) {
        std::cerr << "Timed out talking to the camera: " << e.what() << "\n";
        return 1;
    } catch (const visca::transport_error& e) {
        std::cerr << "Transport error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
