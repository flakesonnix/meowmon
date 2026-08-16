#pragma once

#include <vector>
#include <string>
#include <cstdint>

namespace meowmon {

struct CPUState {
    uint64_t user;
    uint64_t nice;
    uint64_t system;
    uint64_t idle;
    uint64_t iowait;
    uint64_t irq;
    uint64_t softirq;
    uint64_t steal;
    uint64_t guest;
    uint64_t guest_nice;

    uint64_t total_idle() const { return idle + iowait; }
    uint64_t total_non_idle() const { return user + nice + system + irq + softirq + steal; }
    uint64_t total() const { return total_idle() + total_non_idle(); }
};

struct CPUSample {
    double total_usage;
    double user_usage;
    double system_usage;
    double idle_usage;
    double iowait_usage;
    std::vector<double> per_core_usage;
};

class CPUTracker {
public:
    CPUTracker();
    CPUSample get_sample();

private:
    std::vector<CPUState> prev_states;
    std::vector<CPUState> read_states();
    CPUSample calculate_usage(const std::vector<CPUState>& current, const std::vector<CPUState>& previous);
};

} // namespace meowmon
