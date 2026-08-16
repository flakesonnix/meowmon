#include "meowmon/monitor.hpp"
#include "meowmon/tui.hpp"
#include "meowmon/config.hpp"
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc > 1) {
        std::string_view arg(argv[1]);
        if (arg == "--version" || arg == "-v") {
            std::cout << "meowmon v0.1.0" << std::endl;
            return 0;
        }
    }

    try {
        meowmon::Config config = meowmon::ConfigManager::load();
        meowmon::Monitor monitor(config);
        meowmon::TUI tui(monitor, config);
        tui.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
