#include "meowmon/monitor.hpp"
#include "meowmon/tui.hpp"
#include <iostream>

int main() {
    try {
        meowmon::Monitor monitor;
        meowmon::TUI tui(monitor);
        tui.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
