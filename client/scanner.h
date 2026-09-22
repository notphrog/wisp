#ifndef WISP_SCANNER_H
#define WISP_SCANNER_H

#include <string>
#include <vector>
#include <cstdint>

struct FileItem {
    int id;
    std::string name;
    std::string full_path;
    uint64_t size_bytes;
};

struct ScanResult {
    std::vector<FileItem> items;
    uint64_t total_bytes;
    bool exceeds_limit;
};

class DirectoryScanner {
public:
    static constexpr uint64_t MAX_PAYLOAD_BYTES = 500 * 1024 * 1024; // 500MB cap

    ScanResult scan_directory(const std::string& target_path);
    std::vector<FileItem> filter_selection(const ScanResult& result, const std::string& user_input, bool& out_valid);
};

#endif // WISP_SCANNER_H