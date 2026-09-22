#include "ram_buffer.h"

void RamBuffer::store_note(const std::string& pin, const std::string& content) {
    std::lock_guard<std::mutex> lock(buffer_mutex);
    
    // overwrite or create payload entry in ram
    active_notes[pin] = QuickNote{
        content,
        std::chrono::system_clock::now()
    };
}

std::optional<std::string> RamBuffer::fetch_note(const std::string& pin) {
    std::lock_guard<std::mutex> lock(buffer_mutex);
    
    auto it = active_notes.find(pin);
    if (it == active_notes.end()) {
        // payload missed or already purged from RAM
        return std::nullopt;
    }

    auto now = std::chrono::system_clock::now();
    if ((now - it->second.created_at) > NOTE_TTL) {
        // note expired on read attempt
        active_notes.erase(it);
        return std::nullopt;
    }

    return it->second.text_content;
}

void RamBuffer::purge_expired() {
    std::lock_guard<std::mutex> lock(buffer_mutex);
    
    auto now = std::chrono::system_clock::now();
    for (auto it = active_notes.begin(); it != active_notes.end(); ) {
        if ((now - it->second.created_at) > NOTE_TTL) {
            // scrap stale RAM entry
            it = active_notes.erase(it);
        } else {
            ++it;
        }
    }
}