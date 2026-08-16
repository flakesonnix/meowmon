#include "meowmon/monitor.hpp"

namespace meowmon {

Monitor::Monitor() {}

AllStats Monitor::update() {
    AllStats stats;
    stats.system = system_tracker.get_stats();
    stats.memory = memory_tracker.get_stats();
    stats.cpu = cpu_tracker.get_sample();
    stats.disks = disk_tracker.get_stats();
    stats.network = network_tracker.get_stats();
    stats.processes = process_tracker.get_processes(stats.memory.ram_total);
    return stats;
}

void Monitor::kill_process(int pid) {
    process_tracker.kill_process(pid);
}

} // namespace meowmon
