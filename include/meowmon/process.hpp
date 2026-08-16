#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <map>

namespace meowmon {

struct ProcessInfo {
    int pid;
    std::string name;
    std::string user;
    std::string state;
    std::string cmdline;
    double cpu_usage;
    uint64_t mem_rss;
    double mem_percent;
};

class ProcessTracker {
public:
    ProcessTracker();
    std::vector<ProcessInfo> get_processes(uint64_t total_ram);
    bool kill_process(int pid);

private:
    struct ProcStats {
        uint64_t utime;
        uint64_t stime;
        uint64_t uptime;
    };
    std::map<int, ProcStats> prev_proc_stats;
    uint64_t prev_total_jiffies;

    uint64_t get_total_jiffies();
    std::string get_username(uid_t uid);
    std::map<uid_t, std::string> user_cache;
};

} // namespace meowmon
