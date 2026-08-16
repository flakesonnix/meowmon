#pragma once

#include "meowmon/cpu.hpp"
#include "meowmon/memory.hpp"
#include "meowmon/process.hpp"
#include "meowmon/disk.hpp"
#include "meowmon/network.hpp"
#include "meowmon/system.hpp"

namespace meowmon {

struct AllStats {
    SystemStats system;
    CPUSample cpu;
    MemoryStats memory;
    std::vector<DiskStats> disks;
    std::vector<InterfaceStats> network;
    std::vector<ProcessInfo> processes;
};

class Monitor {
public:
    Monitor();
    AllStats update();
    void kill_process(int pid);

private:
    SystemTracker system_tracker;
    CPUTracker cpu_tracker;
    MemoryTracker memory_tracker;
    DiskTracker disk_tracker;
    NetworkTracker network_tracker;
    ProcessTracker process_tracker;
};

} // namespace meowmon
