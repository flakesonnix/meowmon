#pragma once

#include "meowmon/cpu.hpp"
#include "meowmon/memory.hpp"
#include "meowmon/process.hpp"
#include "meowmon/disk.hpp"
#include "meowmon/network.hpp"
#include "meowmon/system.hpp"
#include "meowmon/config.hpp"
#include <deque>

namespace meowmon {

struct AllStats {
    SystemStats system;
    CPUSample cpu;
    MemoryStats memory;
    std::vector<DiskStats> disks;
    std::vector<InterfaceStats> network;
    std::vector<ProcessInfo> processes;

    std::deque<double> cpu_history;
    std::deque<double> mem_history;
};

class Monitor {
public:
    Monitor(const Config& config);
    AllStats update();
    void kill_process(int pid);
    void update_config(const Config& config);

private:
    Config config;
    SystemTracker system_tracker;
    CPUTracker cpu_tracker;
    MemoryTracker memory_tracker;
    DiskTracker disk_tracker;
    NetworkTracker network_tracker;
    ProcessTracker process_tracker;

    std::deque<double> cpu_history;
    std::deque<double> mem_history;
    const size_t max_history = 100;
};

} // namespace meowmon
