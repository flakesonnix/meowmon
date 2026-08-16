#pragma once

#include <string>

namespace meowmon {

struct Config {
    int refresh_rate_ms = 1000;
    std::string default_sort = "cpu";
    bool show_network_lo = false;
};

class ConfigManager {
public:
    static Config load();
    static void save(const Config& config);

private:
    static std::string get_config_path();
};

} // namespace meowmon
