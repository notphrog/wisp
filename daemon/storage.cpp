#include "storage.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>

namespace fs = std::filesystem;

StorageManager::StorageManager(std::string base_dir) : base_storage_dir(std::move(base_dir)) {
    // create storage root if missing
    if (!fs::exists(base_storage_dir)) {
        fs::create_directories(base_storage_dir);
    }
}

bool StorageManager::save_file_payload(const std::string& pin, const std::string& filename, const char* data, size_t length) {
    std::lock_guard<std::mutex> lock(storage_mutex);

    fs::path pin_dir = fs::path(base_storage_dir) / pin;
    if (!fs::exists(pin_dir)) {
        fs::create_directories(pin_dir);
    }

    fs::path target_file = pin_dir / filename;

    std::ofstream out_stream(target_file, std::ios::binary | std::ios::app);
    if (!out_stream.is_open()) {
        return false;
    }

    out_stream.write(data, static_cast<std::streamsize>(length));
    return true;
}

bool StorageManager::get_payload_info(const std::string& pin, SharePayload& out_payload) {
    std::lock_guard<std::mutex> lock(storage_mutex);

    fs::path pin_dir = fs::path(base_storage_dir) / pin;
    if (!fs::exists(pin_dir) || !fs::is_directory(pin_dir)) {
        return false;
    }

    out_payload.pin = pin;
    out_payload.files.clear();

    for (const auto& entry : fs::directory_iterator(pin_dir)) {
        if (fs::is_regular_file(entry.status())) {
            StoredFileMeta meta;
            meta.id = -1; // assigned below, once we have the full sorted list
            meta.filename = entry.path().filename().string();
            meta.filesystem_path = entry.path().string();
            meta.size_bytes = entry.file_size();
            out_payload.files.push_back(meta);
        }
    }

    // directory_iterator order isn't guaranteed stable across calls, so sort
    // by filename first and assign ids from that - keeps download links valid
    // for as long as the file set under this pin doesn't change
    std::sort(out_payload.files.begin(), out_payload.files.end(),
              [](const StoredFileMeta& a, const StoredFileMeta& b) { return a.filename < b.filename; });

    for (size_t i = 0; i < out_payload.files.size(); ++i) {
        out_payload.files[i].id = static_cast<int>(i);
    }

    return !out_payload.files.empty();
}

bool StorageManager::get_file_by_id(const std::string& pin, int file_id, StoredFileMeta& out_meta) {
    SharePayload payload;
    if (!get_payload_info(pin, payload)) {
        return false;
    }

    for (const auto& file : payload.files) {
        if (file.id == file_id) {
            out_meta = file;
            return true;
        }
    }
    return false;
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
                fs::remove_all(entry.path());
            }
        }
    }
}