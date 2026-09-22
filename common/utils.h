#ifndef WISP_UTILS_H
#define WISP_UTILS_H

#include <string>
#include <sstream>
#include <iomanip>

namespace WispUtils {
    // converts raw bytes into readable string e.g. 10.5 MB
    inline std::string format_bytes(uint64_t bytes) {
        double size = static_cast<double>(bytes);
        const char* units[] = {"B", "KB", "MB", "GB"};
        int unit_index = 0;

        while (size >= 1024.0 && unit_index < 3) {
            size /= 1024.0;
            unit_index++;
        }

        std::stringstream ss;
        ss << std::fixed << std::setprecision(1) << size << " " << units[unit_index];
        return ss.str();
    }
}

#endif // WISP_UTILS_H