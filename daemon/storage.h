#ifndef WISP_STORAGE_H
#define WISP_STORAGE_H

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>
#include <mutex>

struct StoredFileMeta {
    int id;                      // stable index assigned when listing (sorted by filename)
    std::string filename;
    std::string filesystem_path;
    uint64_t size_bytes;
};

struct SharePayload {
    std::string pin;
    std::vector<StoredFileMeta> files;
    std::chrono::system_clock::time_point created_at;
};

class StorageManager {
public:
    // storage location on pi microSD card
    explicit StorageManager(std::string base_dir = "/home/admin/wisp_data");

    // creates folder for pin and appends an incoming chunk to filename
    bool save_file_payload(const std::string& pin, const std::string& filename, const char* data, size_t length);

    // retrieves metadata for active pin; ids are assigned by sorted filename
    // order so they stay stable across repeated calls for an unchanged set of files
    bool get_payload_info(const std::string& pin, SharePayload& out_payload);

    // looks up a single file within a pin's payload by its listing id
    bool get_file_by_id(const std::string& pin, int file_id, StoredFileMeta& out_meta);

    // purges shares older than 48 hours
    void enforce_ttl_cleanup();

private:
    std::string base_storage_dir;
    std::mutex storage_mutex; // prevents race conditions on disk read/write
};

#endif // WISP_STORAGE_H