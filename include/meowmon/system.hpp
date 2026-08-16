#pragma once

#include <string>
#include <vector>

namespace meowmon {

struct SystemStats {
    std::string hostname;
    std::string kernel;
    std::string uptime;
    int cpu_count;
    std::vector<double> load_avg;
};

class SystemTracker {
public:
    SystemTracker();
    SystemStats get_stats();

private:
    std::string format_uptime(long seconds);
};

} // namespace meowmon
