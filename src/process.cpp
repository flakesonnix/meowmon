#include "meowmon/process.hpp"
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pwd.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <signal.h>

namespace meowmon {

ProcessTracker::ProcessTracker() {
    prev_total_jiffies = get_total_jiffies();
}

std::vector<ProcessInfo> ProcessTracker::get_processes(uint64_t total_ram) {
    std::vector<ProcessInfo> processes;
    DIR* dir = opendir("/proc");
    if (!dir) return processes;

    uint64_t current_total_jiffies = get_total_jiffies();
    uint64_t total_jiffies_diff = current_total_jiffies - prev_total_jiffies;

    struct dirent* entry;
    std::map<int, ProcStats> current_proc_stats;
    int process_count = 0;

    while ((entry = readdir(dir)) != nullptr && process_count < 1000) {
        if (entry->d_type != DT_DIR) continue;

        int pid = 0;
        try {
            pid = std::stoi(entry->d_name);
        } catch (...) {
            continue;
        }

        std::string path = "/proc/" + std::string(entry->d_name);

        // Read stats
        std::ifstream stat_file(path + "/stat");
        if (!stat_file) continue;

        std::string line;
        std::getline(stat_file, line);

        // Name is between the first '(' and the last ')'
        size_t open_paren = line.find('(');
        size_t close_paren = line.rfind(')');
        if (open_paren == std::string::npos || close_paren == std::string::npos || close_paren <= open_paren) continue;

        std::string name = line.substr(open_paren + 1, close_paren - open_paren - 1);

        if (close_paren + 2 >= line.length()) continue;
        std::istringstream iss(line.substr(close_paren + 2));

        char state_char = ' ';
        int ppid = 0, pgrp = 0, session = 0, tty_nr = 0, tpgid = 0;
        unsigned int flags = 0;
        unsigned long minflt = 0, cminflt = 0, majflt = 0, cmajflt = 0, utime = 0, stime = 0;
        long cutime = 0, cstime = 0, priority = 0, nice = 0, num_threads = 0, itrealvalue = 0;
        unsigned long long starttime = 0;
        unsigned long vsize = 0;
        long rss = 0;

        if (!(iss >> state_char >> ppid >> pgrp >> session >> tty_nr >> tpgid >> flags
            >> minflt >> cminflt >> majflt >> cmajflt >> utime >> stime
            >> cutime >> cstime >> priority >> nice >> num_threads >> itrealvalue
            >> starttime >> vsize >> rss)) {
            continue;
        }

        // User info
        struct stat st;
        std::string user = "unknown";
        if (stat(path.c_str(), &st) == 0) {
            user = get_username(st.st_uid);
        }

        // Read cmdline
        std::string cmdline;
        std::ifstream cmd_file(path + "/cmdline");
        if (cmd_file) {
            char buffer[4096];
            cmd_file.read(buffer, sizeof(buffer));
            std::streamsize bytes_read = cmd_file.gcount();
            if (bytes_read > 0) {
                cmdline.assign(buffer, static_cast<size_t>(bytes_read));
                std::replace(cmdline.begin(), cmdline.end(), '\0', ' ');
                // Trim trailing space
                if (!cmdline.empty() && cmdline.back() == ' ') cmdline.pop_back();
            }
        }

        ProcessInfo info;
        info.pid = pid;
        info.name = name;
        info.user = user;
        info.state = std::string(1, state_char);
        info.cmdline = cmdline;
        info.mem_rss = (rss > 0) ? (uint64_t)rss * getpagesize() : 0;
        info.mem_percent = total_ram > 0 ? 100.0 * info.mem_rss / total_ram : 0.0;

        // CPU Usage calculation
        uint64_t total_time = utime + stime;
        if (prev_proc_stats.count(pid) && total_jiffies_diff > 0) {
            uint64_t prev_time = prev_proc_stats[pid].utime + prev_proc_stats[pid].stime;
            if (total_time >= prev_time) {
                info.cpu_usage = 100.0 * (total_time - prev_time) / total_jiffies_diff;
            } else {
                info.cpu_usage = 0.0;
            }
        } else {
            info.cpu_usage = 0.0;
        }

        current_proc_stats[pid] = {utime, stime, 0};
        processes.push_back(info);
        process_count++;
    }
    closedir(dir);

    prev_proc_stats = std::move(current_proc_stats);
    prev_total_jiffies = current_total_jiffies;

    return processes;
}

bool ProcessTracker::kill_process(int pid) {
    return kill(pid, SIGTERM) == 0;
}

uint64_t ProcessTracker::get_total_jiffies() {
    std::ifstream file("/proc/stat");
    std::string line;
    if (!std::getline(file, line)) return 0;
    std::istringstream iss(line);
    std::string cpu;
    uint64_t user = 0, nice = 0, system = 0, idle = 0, iowait = 0, irq = 0, softirq = 0, steal = 0, guest = 0, guest_nice = 0;
    iss >> cpu >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal >> guest >> guest_nice;
    return user + nice + system + idle + iowait + irq + softirq + steal;
}

std::string ProcessTracker::get_username(uid_t uid) {
    if (user_cache.count(uid)) return user_cache[uid];
    struct passwd* pw = getpwuid(uid);
    if (pw) {
        user_cache[uid] = pw->pw_name;
        return pw->pw_name;
    }
    return std::to_string(uid);
}

} // namespace meowmon
