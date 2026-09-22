#include "storage.h"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

StorageManager::StorageManager(std::string base_dir) : base_storage_dir(std::move(base_dir)) {
    // create storage root if missing
    if (!fs::exists(base_storage_dir)) {
        fs::create_directories(base_storage_dir);
    }
}

bool StorageManager::save_file_payload(const std::string& pin, const std::string& filename, const char* data, size_t length) {
    std::lock_guard<std::mutex> lock(storage_mutex);

    // create pin folder inside storage root
    fs::path pin_dir = fs::path(base_storage_dir) / pin;
    if (!fs::exists(pin_dir)) {
        fs::create_directories(pin_dir);
    }

    fs::path target_file = pin_dir / filename;

    // write binary stream directly to disk
    std::ofstream out_stream(target_file, std::ios::binary | std::ios::app);
    if (!out_stream.is_open()) {
        // failed to open file handle on pi disk
        return false;
    }

    out_stream.write(data, length);
    return true; // successfully appended chunk to disk
}

bool StorageManager::get_payload_info(const std::string& pin, SharePayload& out_payload) {
    std::lock_guard<std::mutex> lock(storage_mutex);

    fs::path pin_dir = fs::path(base_storage_dir) / pin;
    if (!fs::exists(pin_dir) || !fs::is_directory(pin_dir)) {
        // payload folder missing or wiped
        return false;
    }

    out_payload.pin = pin;
    out_payload.files.clear();

    for (const auto& entry : fs::directory_iterator(pin_dir)) {
        if (fs::is_regular_file(entry.status())) {
            StoredFileMeta meta;
            meta.filename = entry.path().filename().string();
            meta.filesystem_path = entry.path().string();
            meta.size_bytes = entry.file_size();
            out_payload.files.push_back(meta);
        }
    }

    return !out_payload.files.empty();
}

void StorageManager::enforce_ttl_cleanup() {
    std::lock_guard<std::mutex> lock(storage_mutex);

    auto now = fs::file_time_type::clock::now();
    constexpr auto MAX_TTL = std::chrono::hours(48);

    if (!fs::exists(base_storage_dir)) return;

    for (const auto& entry : fs::directory_iterator(base_storage_dir)) {
        if (fs::is_directory(entry.status())) {
            auto last_write = fs::last_write_time(entry.path());
            if ((now - last_write) > MAX_TTL) {
                // remove stale payload folder from disk
                fs::remove_all(entry.path());
            }
        }
    }
}