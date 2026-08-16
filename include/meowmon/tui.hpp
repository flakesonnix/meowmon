#pragma once

#include "meowmon/monitor.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>

namespace meowmon {

class TUI {
public:
    TUI(Monitor& monitor, Config& config);
    void run();

private:
    Monitor& monitor;
    Config& config;
    AllStats stats;
    int selected_process = 0;
    std::string sort_by = "cpu";
    bool show_kill_dialog = false;
    bool show_settings = false;

    // Settings menu state
    int selected_setting = 0;

    ftxui::Element render_cpu();
    ftxui::Element render_memory();
    ftxui::Element render_system();
    ftxui::Element render_disks();
    ftxui::Element render_network();
    ftxui::Element render_processes();
    ftxui::Element render_header();
    ftxui::Element render_graph(const std::deque<double>& data, ftxui::Color color);

    void sort_processes();
    ftxui::Color ColorByPercentage(double percentage);
    std::string FormatBytes(uint64_t bytes, bool rate = false);
};

} // namespace meowmon
