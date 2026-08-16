#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <map>
#include <chrono>

namespace meowmon {

struct InterfaceStats {
    std::string name;
    uint64_t rx_bytes;
    uint64_t tx_bytes;
    uint64_t rx_packets;
    uint64_t tx_packets;
    double rx_rate; // bytes per second
    double tx_rate; // bytes per second
};

class NetworkTracker {
public:
    NetworkTracker();
    std::vector<InterfaceStats> get_stats();

private:
    struct RawStats {
        uint64_t rx_bytes;
        uint64_t tx_bytes;
        uint64_t rx_packets;
        uint64_t tx_packets;
    };
    std::map<std::string, RawStats> prev_stats;
    std::chrono::steady_clock::time_point prev_time;

    std::map<std::string, RawStats> read_raw_stats();
};

} // namespace meowmon
