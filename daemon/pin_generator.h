#ifndef WISP_PIN_GENERATOR_H
#define WISP_PIN_GENERATOR_H

#include <random>
#include <string>
#include <unordered_set>
#include "storage.h"
#include "ram_buffer.h"

class PinGenerator {
public:
    // generates a non-colliding pin across both active disk storage and ram notes
    static std::string generate_unique_pin(StorageManager& storage, RamBuffer& ram) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_int_distribution<uint16_t> dis(1000, 9998);

        // reserved system and easter egg channels
        static const std::unordered_set<uint16_t> reserved_pins = {
            1337, // secret debug view
            4200  // system stats channel
        };

        SharePayload dummy_payload;

        while (true) {
            uint16_t candidate = dis(gen);
            
            // skip reserved functional pins
            if (reserved_pins.find(candidate) != reserved_pins.end()) {
                continue;
            }

            std::string pin_str = std::to_string(candidate);

            // check if pin is currently active in ram notes
            if (ram.fetch_note(pin_str).has_value()) {
                continue; // collision in ram, retry
            }

            // check if pin is currently active in disk storage
            if (storage.get_payload_info(pin_str, dummy_payload)) {
                continue; // collision on disk, retry
            }

            return pin_str; // unique pin confirmed
        }
    }

    static bool is_community_board(const std::string& pin) {
        return pin == "0000";
    }

    static bool is_announcement_channel(const std::string& pin) {
        return pin == "9999";
    }
};

#endif // WISP_PIN_GENERATOR_H