#include "scanner.h"
#include "../common/utils.h"
#include <filesystem>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

namespace WispUI {
    const std::string INVALID_PATH_ERR = "[wisp] path does not exist or cannot be opened.";
    const std::string EXCEEDS_LIMIT_ERR = "[wisp] total payload exceeds 500MB limit.";
    const std::string INVALID_INPUT_MSG = "[wisp] invalid selection! please enter numbers (e.g., '1 2 4') or 'all'.";
}

ScanResult DirectoryScanner::scan_directory(const std::string& target_path) {
    ScanResult result;
    result.total_bytes = 0;
    result.exceeds_limit = false;

    if (!fs::exists(target_path)) {
        std::cout << WispUI::INVALID_PATH_ERR << std::endl;
        return result;
    }

    int current_id = 1;

    if (fs::is_regular_file(target_path)) {
        uint64_t sz = fs::file_size(target_path);
        FileItem item{current_id, fs::path(target_path).filename().string(), target_path, sz};
        result.items.push_back(item);
        result.total_bytes += sz;
    } 
    else if (fs::is_directory(target_path)) {
        for (const auto& entry : fs::directory_iterator(target_path)) {
            if (fs::is_regular_file(entry.status())) {
                uint64_t sz = entry.file_size();
                FileItem item{current_id++, entry.path().filename().string(), entry.path().string(), sz};
                result.items.push_back(item);
                result.total_bytes += sz;
            }
        }
    }

    if (result.total_bytes > MAX_PAYLOAD_BYTES) {
        result.exceeds_limit = true;
        std::cout << WispUI::EXCEEDS_LIMIT_ERR << std::endl;
    }

    return result;
}

std::vector<FileItem> DirectoryScanner::filter_selection(const ScanResult& result, const std::string& user_input, bool& out_valid) {
    std::vector<FileItem> selected;
    out_valid = true;

    std::string clean_input = user_input;
    clean_input.erase(0, clean_input.find_first_not_of(" \t\r\n"));
    clean_input.erase(clean_input.find_last_not_of(" \t\r\n") + 1);

    if (clean_input.empty()) {
        out_valid = false;
        std::cout << WispUI::INVALID_INPUT_MSG << std::endl;
        return selected;
    }

    std::string lower_input = clean_input;
    std::transform(lower_input.begin(), lower_input.end(), lower_input.begin(), ::tolower);

    if (lower_input == "all" || lower_input == "a") {
        return result.items;
    }

    std::stringstream ss(clean_input);
    std::string token;
    
    while (ss >> token) {
        bool is_number = !token.empty() && std::all_of(token.begin(), token.end(), ::isdigit);

        if (!is_number) {
            out_valid = false;
            std::cout << WispUI::INVALID_INPUT_MSG << std::endl;
            return std::vector<FileItem>();
        }

        int target_id = std::stoi(token);
        bool found = false;

        for (const auto& item : result.items) {
            if (item.id == target_id) {
                selected.push_back(item);
                found = true;
                break;
            }
        }

        if (!found) {
            out_valid = false;
            std::cout << "[wisp] index " << target_id << " is out of range." << std::endl;
            return std::vector<FileItem>();
        }
    }

    return selected;
}