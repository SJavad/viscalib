// Example: control a Sony VISCA camera over the network (VISCA-over-IP, UDP).
//
// Build & run:
//   cmake --build . --target viscalib_ip_example
//   ./viscalib_ip_example            (edit the host below first)

#include <visca/visca.hpp>

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    visca::IpConfig config;
    config.host = "192.168.1.88";  // your camera's IP address
    config.port = 52381;           // standard VISCA-over-IP port
    config.encapsulate = true;     // set false if your camera expects raw VISCA bytes over UDP

    auto transport = std::make_shared<visca::IpTransport>(config);
    visca::Camera camera(transport, /*address=*/1);

    try {
        camera.connect();

        // Recommended once after opening an encapsulated VISCA-over-IP
        // connection, so the camera's sequence-number tracking starts fresh.
        transport->reset_sequence_number();

        std::cout << "Power state: " << (camera.get_power_state() ? "on" : "off") << "\n";

        std::cout << "Recalling preset 1...\n";
        camera.preset_recall(1);

        std::cout << "Panning/tilting to center (home)...\n";
        camera.pan_tilt_home();

        std::cout << "Zooming to a direct position...\n";
        camera.zoom_direct(0x2000);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::cout << "Zoom position: " << camera.get_zoom_position() << "\n";

        auto [pan, tilt] = camera.get_pan_tilt_position();
        std::cout << "Pan/tilt position: " << pan << ", " << tilt << "\n";

        camera.disconnect();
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
