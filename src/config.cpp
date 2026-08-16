#include "meowmon/config.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstdlib>

namespace meowmon {

namespace fs = std::filesystem;

std::string ConfigManager::get_config_path() {
    const char* home = std::getenv("HOME");
    if (!home) return "meowmon.conf";

    fs::path config_dir = fs::path(home) / ".config" / "meowmon";
    try {
        if (!fs::exists(config_dir)) {
            fs::create_directories(config_dir);
        }
        return (config_dir / "config.conf").string();
    } catch (...) {
        return "meowmon.conf";
    }
}

Config ConfigManager::load() {
    Config config;
    std::ifstream file(get_config_path());
    if (!file) return config;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string key, value;
        if (std::getline(iss, key, '=') && std::getline(iss, value)) {
            try {
                if (key == "refresh_rate_ms") {
                    config.refresh_rate_ms = std::stoi(value);
                    if (config.refresh_rate_ms < 100) config.refresh_rate_ms = 100;
                    if (config.refresh_rate_ms > 10000) config.refresh_rate_ms = 10000;
                }
                else if (key == "default_sort") config.default_sort = value;
                else if (key == "show_network_lo") config.show_network_lo = (value == "true");
            } catch (...) {
                // Ignore malformed values
            }
        }
    }
    return config;
}

void ConfigManager::save(const Config& config) {
    std::ofstream file(get_config_path());
    if (!file) return;

    file << "refresh_rate_ms=" << config.refresh_rate_ms << "\n";
    file << "default_sort=" << config.default_sort << "\n";
    file << "show_network_lo=" << (config.show_network_lo ? "true" : "false") << "\n";
}

} // namespace meowmon
