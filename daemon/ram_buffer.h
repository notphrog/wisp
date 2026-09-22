#ifndef WISP_RAM_BUFFER_H
#define WISP_RAM_BUFFER_H

#include <string>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <optional>

struct QuickNote {
    std::string text_content;
    std::chrono::system_clock::time_point created_at;
};

class RamBuffer {
public:
    // change this value freely to test different decay durations
    static constexpr std::chrono::minutes NOTE_TTL{10};

    // stores ephemeral note linked to a pin
    void store_note(const std::string& pin, const std::string& content);

    // retrieves note if it exists and has not expired
    std::optional<std::string> fetch_note(const std::string& pin);

    // cleans up notes older than the configured TTL
    void purge_expired();

private:
    std::unordered_map<std::string, QuickNote> active_notes;
    std::mutex buffer_mutex; // dynamic locking for thread safety
};

#endif // WISP_RAM_BUFFER_H