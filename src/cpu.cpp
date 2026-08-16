#include "meowmon/cpu.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace meowmon {

CPUTracker::CPUTracker() {
    prev_states = read_states();
}

CPUSample CPUTracker::get_sample() {
    auto current_states = read_states();
    auto sample = calculate_usage(current_states, prev_states);
    prev_states = std::move(current_states);
    return sample;
}

std::vector<CPUState> CPUTracker::read_states() {
    std::vector<CPUState> states;
    std::ifstream file("/proc/stat");
    std::string line;

    while (std::getline(file, line)) {
        if (line.compare(0, 3, "cpu") == 0) {
            std::istringstream iss(line);
            std::string cpu_label;
            CPUState state{};
            iss >> cpu_label >> state.user >> state.nice >> state.system >> state.idle
                >> state.iowait >> state.irq >> state.softirq >> state.steal
                >> state.guest >> state.guest_nice;
            states.push_back(state);
        } else if (!states.empty()) {
            // "cpu" lines are at the top of /proc/stat
            break;
        }
    }
    return states;
}

CPUSample CPUTracker::calculate_usage(const std::vector<CPUState>& current, const std::vector<CPUState>& previous) {
    CPUSample sample{};
    if (current.empty() || previous.empty() || current.size() != previous.size()) {
        return sample;
    }

    auto calc = [](const CPUState& cur, const CPUState& prev) {
        uint64_t total_diff = cur.total() - prev.total();
        uint64_t idle_diff = cur.total_idle() - prev.total_idle();

        if (total_diff == 0) return 0.0;
        return 100.0 * (total_diff - idle_diff) / static_cast<double>(total_diff);
    };

    // Index 0 is the aggregate CPU
    sample.total_usage = calc(current[0], previous[0]);

    // Individual cores
    for (size_t i = 1; i < current.size(); ++i) {
        sample.per_core_usage.push_back(calc(current[i], previous[i]));
    }

    // Detailed breakdown for aggregate (optional but good for features)
    uint64_t total_diff = current[0].total() - previous[0].total();
    if (total_diff > 0) {
        sample.user_usage = 100.0 * (current[0].user - previous[0].user) / total_diff;
        sample.system_usage = 100.0 * (current[0].system - previous[0].system) / total_diff;
        sample.idle_usage = 100.0 * (current[0].idle - previous[0].idle) / total_diff;
        sample.iowait_usage = 100.0 * (current[0].iowait - previous[0].iowait) / total_diff;
    }

    return sample;
}

} // namespace meowmon
