#pragma once

#include <vector>
#include <string>
#include <cstdint>

namespace meowmon {

struct DiskStats {
    std::string mountpoint;
    std::string filesystem;
    uint64_t total;
    uint64_t used;
    uint64_t free;
    double percent;
};

class DiskTracker {
public:
    DiskTracker();
    std::vector<DiskStats> get_stats();
};

} // namespace meowmon
