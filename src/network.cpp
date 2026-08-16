#include "meowmon/network.hpp"
#include <fstream>
#include <sstream>

namespace meowmon {

NetworkTracker::NetworkTracker() {
    prev_stats = read_raw_stats();
    prev_time = std::chrono::steady_clock::now();
}

std::vector<InterfaceStats> NetworkTracker::get_stats() {
    auto current_stats = read_raw_stats();
    auto current_time = std::chrono::steady_clock::now();

    std::chrono::duration<double> duration = current_time - prev_time;
    double seconds = duration.count();

    std::vector<InterfaceStats> results;
    for (auto const& [name, current] : current_stats) {
        InterfaceStats stats;
        stats.name = name;
        stats.rx_bytes = current.rx_bytes;
        stats.tx_bytes = current.tx_bytes;
        stats.rx_packets = current.rx_packets;
        stats.tx_packets = current.tx_packets;

        if (prev_stats.count(name) && seconds > 0) {
            auto const& prev = prev_stats[name];
            stats.rx_rate = (current.rx_bytes - prev.rx_bytes) / seconds;
            stats.tx_rate = (current.tx_bytes - prev.tx_bytes) / seconds;
        } else {
            stats.rx_rate = 0;
            stats.tx_rate = 0;
        }
        results.push_back(stats);
    }

    prev_stats = std::move(current_stats);
    prev_time = current_time;
    return results;
}

std::map<std::string, NetworkTracker::RawStats> NetworkTracker::read_raw_stats() {
    std::map<std::string, RawStats> stats;
    std::ifstream file("/proc/net/dev");
    std::string line;

    // Skip first two lines (headers)
    std::getline(file, line);
    std::getline(file, line);

    while (std::getline(file, line)) {
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;

        std::string name = line.substr(0, colon);
        // Trim leading/trailing whitespace
        name.erase(0, name.find_first_not_of(" \t"));
        name.erase(name.find_last_not_of(" \t") + 1);

        std::istringstream iss(line.substr(colon + 1));
        RawStats raw{};
        uint64_t dummy;
        iss >> raw.rx_bytes >> raw.rx_packets >> dummy >> dummy >> dummy >> dummy >> dummy >> dummy
            >> raw.tx_bytes >> raw.tx_packets;

        stats[name] = raw;
    }
    return stats;
}

} // namespace meowmon
