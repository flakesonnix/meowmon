#include "meowmon/system.hpp"
#include <unistd.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace meowmon {

SystemTracker::SystemTracker() {}

SystemStats SystemTracker::get_stats() {
    SystemStats stats;

    // Hostname
    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) == 0) {
        stats.hostname = hostname;
    }

    // Kernel
    struct utsname buffer;
    if (uname(&buffer) == 0) {
        stats.kernel = buffer.release;
    }

    // Uptime and Load Average
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        stats.uptime = format_uptime(info.uptime);
        stats.load_avg = {
            static_cast<double>(info.loads[0]) / 65536.0,
            static_cast<double>(info.loads[1]) / 65536.0,
            static_cast<double>(info.loads[2]) / 65536.0
        };
        stats.cpu_count = get_nprocs();
    }

    return stats;
}

std::string SystemTracker::format_uptime(long seconds) {
    long days = seconds / (24 * 3600);
    seconds %= (24 * 3600);
    long hours = seconds / 3600;
    seconds %= 3600;
    long minutes = seconds / 60;
    seconds %= 60;

    std::ostringstream oss;
    if (days > 0) oss << days << "d ";
    oss << std::setfill('0') << std::setw(2) << hours << ":"
        << std::setfill('0') << std::setw(2) << minutes << ":"
        << std::setfill('0') << std::setw(2) << seconds;
    return oss.str();
}

} // namespace meowmon
