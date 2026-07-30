#include "../include/visca/visca_types.hpp"

namespace visca {

std::string error_code_to_string(uint8_t code) {
    switch (code) {
        case 0x01: return "Message length error";
        case 0x02: return "Syntax error";
        case 0x03: return "Command buffer full";
        case 0x04: return "Command canceled";
        case 0x05: return "No socket (to be canceled)";
        case 0x41: return "Command not executable (busy or not applicable)";
        default: {
            static const char* hex = "0123456789ABCDEF";
            std::string s(2, '0');
            s[0] = hex[(code >> 4) & 0xF];
            s[1] = hex[code & 0xF];
            return "Unknown VISCA error (0x" + s + ")";
        }
    }
}

} // namespace visca