#include "meowmon/monitor.hpp"
#include <algorithm>

namespace meowmon {

Monitor::Monitor(const Config& cfg) : config(cfg) {}

AllStats Monitor::update() {
    AllStats stats;
    stats.system = system_tracker.get_stats();
    stats.memory = memory_tracker.get_stats();
    stats.cpu = cpu_tracker.get_sample();
    stats.disks = disk_tracker.get_stats();

    auto raw_network = network_tracker.get_stats();
    if (!config.show_network_lo) {
        for (const auto& net : raw_network) {
            if (net.name != "lo") {
                stats.network.push_back(net);
            }
        }
    } else {
        stats.network = std::move(raw_network);
    }

    stats.processes = process_tracker.get_processes(stats.memory.ram_total);

    // Update history
    cpu_history.push_back(std::clamp(stats.cpu.total_usage, 0.0, 100.0));
    if (cpu_history.size() > max_history) cpu_history.pop_front();

    double mem_pct = stats.memory.ram_total > 0 ? (double)stats.memory.ram_used / stats.memory.ram_total * 100.0 : 0.0;
    mem_history.push_back(std::clamp(mem_pct, 0.0, 100.0));
    if (mem_history.size() > max_history) mem_history.pop_front();

    stats.cpu_history = cpu_history;
    stats.mem_history = mem_history;

    return stats;
}

void Monitor::kill_process(int pid) {
    process_tracker.kill_process(pid);
}

void Monitor::update_config(const Config& cfg) {
    config = cfg;
}

} // namespace meowmon
