#pragma once

#include <cstdint>

namespace meowmon {

struct MemoryStats {
    uint64_t ram_total;
    uint64_t ram_free;
    uint64_t ram_available;
    uint64_t ram_used;
    uint64_t swap_total;
    uint64_t swap_free;
    uint64_t swap_used;
};

class MemoryTracker {
public:
    MemoryTracker();
    MemoryStats get_stats();
};

} // namespace meowmon
