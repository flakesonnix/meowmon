#pragma once

#include "meowmon/monitor.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

namespace meowmon {

class TUI {
public:
    TUI(Monitor& monitor);
    void run();

private:
    Monitor& monitor;
    AllStats stats;
    int selected_process = 0;
    std::string sort_by = "cpu";
    bool ascending = false;

    ftxui::Element render_cpu();
    ftxui::Element render_memory();
    ftxui::Element render_system();
    ftxui::Element render_disks();
    ftxui::Element render_network();
    ftxui::Element render_processes();

    void sort_processes();
};

} // namespace meowmon
