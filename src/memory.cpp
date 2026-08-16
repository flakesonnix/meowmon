#include "meowmon/memory.hpp"
#include <fstream>
#include <string>
#include <sstream>

namespace meowmon {

MemoryTracker::MemoryTracker() {}

MemoryStats MemoryTracker::get_stats() {
    MemoryStats stats{};
    std::ifstream file("/proc/meminfo");
    std::string line;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string key;
        uint64_t value;
        std::string unit;

        if (!(iss >> key >> value >> unit)) continue;

        if (key == "MemTotal:") stats.ram_total = value * 1024;
        else if (key == "MemFree:") stats.ram_free = value * 1024;
        else if (key == "MemAvailable:") stats.ram_available = value * 1024;
        else if (key == "SwapTotal:") stats.swap_total = value * 1024;
        else if (key == "SwapFree:") stats.swap_free = value * 1024;
    }

    // Calculation: Used = Total - Available (if Available is present in kernel, which it usually is)
    // If MemAvailable is not found, fallback to Total - Free
    if (stats.ram_available > 0) {
        stats.ram_used = stats.ram_total - stats.ram_available;
    } else {
        stats.ram_used = stats.ram_total - stats.ram_free;
    }

    stats.swap_used = stats.swap_total - stats.swap_free;

    return stats;
}

} // namespace meowmon
