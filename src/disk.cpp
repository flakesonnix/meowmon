#include "meowmon/disk.hpp"
#include <sys/statvfs.h>
#include <fstream>
#include <sstream>
#include <set>

namespace meowmon {

DiskTracker::DiskTracker() {}

std::vector<DiskStats> DiskTracker::get_stats() {
    std::vector<DiskStats> results;
    std::ifstream file("/proc/mounts");
    std::string line;
    std::set<std::string> seen_mounts;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string device, mountpoint, fs_type, options;
        if (!(iss >> device >> mountpoint >> fs_type >> options)) continue;

        // Skip virtual filesystems
        if (device.compare(0, 1, "/") != 0) continue;
        if (seen_mounts.count(mountpoint)) continue;

        struct statvfs vfs;
        if (statvfs(mountpoint.c_str(), &vfs) == 0) {
            DiskStats stats;
            stats.mountpoint = mountpoint;
            stats.filesystem = fs_type;

            stats.total = vfs.f_blocks * vfs.f_frsize;
            stats.free = vfs.f_bavail * vfs.f_frsize;
            stats.used = stats.total - (vfs.f_bfree * vfs.f_frsize);

            if (stats.total > 0) {
                stats.percent = 100.0 * stats.used / stats.total;
            } else {
                stats.percent = 0.0;
            }

            results.push_back(stats);
            seen_mounts.insert(mountpoint);
        }
    }

    return results;
}

} // namespace meowmon
