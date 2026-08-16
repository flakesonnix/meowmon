#include "meowmon/tui.hpp"
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/canvas.hpp>
#include <iomanip>
#include <sstream>
#include <thread>
#include <algorithm>
#include <cmath>

namespace meowmon {

using namespace ftxui;

TUI::TUI(Monitor& m, Config& c) : monitor(m), config(c) {
    stats = monitor.update();
    sort_by = config.default_sort;
}

void TUI::run() {
    auto screen = ScreenInteractive::Fullscreen();

    auto main_renderer = Renderer([&] {
        stats = monitor.update();
        sort_processes();

        if (stats.processes.empty()) {
            selected_process = 0;
        } else {
            selected_process = std::clamp(selected_process, 0, (int)stats.processes.size() - 1);
        }

        auto dashboard = vbox(Elements{
            render_header(),
            hbox(Elements{
                vbox(Elements{
                    render_cpu() | flex,
                }) | flex_grow,
                vbox(Elements{
                    render_system(),
                    render_memory() | flex,
                    render_network(),
                    render_disks(),
                }) | size(WIDTH, EQUAL, 40),
            }) | flex,
            render_processes() | size(HEIGHT, GREATER_THAN, 10),
            hbox(Elements{
                text(" q:Quit  k:Kill  s:Settings  r:Refresh  c:CPU  m:Mem  p:PID  n:Name ") | color(Color::GrayDark) | border,
                filler() | flex,
                text(" Sorting: " + sort_by + " ") | bold | color(Color::Cyan) | border,
            })
        });

        if (show_kill_dialog) {
            bool valid_selection = selected_process >= 0 && selected_process < (int)stats.processes.size();
            auto dialog = vbox(Elements{
                text(" Kill Process? ") | bold | center,
                separator(),
                text(valid_selection ? "Do you want to send SIGTERM to:" : "No process selected.") | center,
                text(valid_selection ? (stats.processes[selected_process].name + " (PID: " + std::to_string(stats.processes[selected_process].pid) + ")") : "") | color(Color::Red) | center,
                separator(),
                hbox(Elements{
                    text(valid_selection ? " [Y]es " : " [O]k  ") | border | color(Color::Green),
                    text(" [N]o  ") | border | color(Color::Red),
                }) | center,
            }) | border | bgcolor(Color::Black) | clear_under | center;

            return dbox(Elements{ dashboard, dialog });
        }

        if (show_settings) {
            auto settings = vbox(Elements{
                text(" meowmon Settings ") | bold | center | color(Color::Magenta),
                separator(),
                hbox(Elements{ text(" Refresh Rate: "), text(std::to_string(config.refresh_rate_ms) + " ms") | color(Color::Cyan) }),
                hbox(Elements{ text(" [1] 200ms  [2] 500ms  [3] 1000ms  [4] 2000ms ") }) | color(Color::GrayDark),
                separator(),
                hbox(Elements{ text(" Show 'lo' Net: "), text(config.show_network_lo ? "ON" : "OFF") | color(config.show_network_lo ? Color::Green : Color::Red) }),
                text(" [L] Toggle ") | color(Color::GrayDark),
                separator(),
                text(" [S] Save & Close ") | bold | center | color(Color::Green),
            }) | border | size(WIDTH, EQUAL, 50) | bgcolor(Color::Black) | clear_under | center;

            return dbox(Elements{ dashboard, settings });
        }

        return dashboard;
    });

    auto component = CatchEvent(main_renderer, [&](Event event) {
        if (show_kill_dialog) {
            if (event == Event::Character('y') || event == Event::Character('Y')) {
                if (selected_process >= 0 && selected_process < (int)stats.processes.size()) {
                    monitor.kill_process(stats.processes[selected_process].pid);
                }
                show_kill_dialog = false;
                return true;
            }
            if (event == Event::Character('n') || event == Event::Character('N') || event == Event::Character('o') || event == Event::Character('O') || event == Event::Escape) {
                show_kill_dialog = false;
                return true;
            }
            return true;
        }

        if (show_settings) {
            if (event == Event::Character('1')) { config.refresh_rate_ms = 200; return true; }
            if (event == Event::Character('2')) { config.refresh_rate_ms = 500; return true; }
            if (event == Event::Character('3')) { config.refresh_rate_ms = 1000; return true; }
            if (event == Event::Character('4')) { config.refresh_rate_ms = 2000; return true; }
            if (event == Event::Character('l') || event == Event::Character('L')) {
                config.show_network_lo = !config.show_network_lo;
                monitor.update_config(config);
                return true;
            }
            if (event == Event::Character('s') || event == Event::Character('S') || event == Event::Escape) {
                ConfigManager::save(config);
                show_settings = false;
                return true;
            }
            return true;
        }

        if (event == Event::Character('q')) { screen.ExitLoopClosure()(); return true; }
        if (event == Event::Character('s')) { show_settings = true; return true; }
        if (event == Event::Character('c')) { sort_by = "cpu"; return true; }
        if (event == Event::Character('m')) { sort_by = "mem"; return true; }
        if (event == Event::Character('p')) { sort_by = "pid"; return true; }
        if (event == Event::Character('n')) { sort_by = "name"; return true; }
        if (event == Event::Character('r')) { stats = monitor.update(); return true; }

        if (event == Event::ArrowDown) {
            selected_process = std::min(selected_process + 1, (int)stats.processes.size() - 1);
            return true;
        }
        if (event == Event::ArrowUp) {
            selected_process = std::max(selected_process - 1, 0);
            return true;
        }
        if (event == Event::Character('k')) {
            if (selected_process >= 0 && selected_process < (int)stats.processes.size()) {
                show_kill_dialog = true;
            }
            return true;
        }

        return false;
    });

    std::atomic<bool> refresh_ui = true;
    std::thread refresh_thread([&] {
        while (refresh_ui) {
            std::this_thread::sleep_for(std::chrono::milliseconds(config.refresh_rate_ms));
            screen.PostEvent(Event::Custom);
        }
    });

    try {
        screen.Loop(component);
    } catch (...) {
        refresh_ui = false;
        if (refresh_thread.joinable()) refresh_thread.join();
        throw;
    }

    refresh_ui = false;
    if (refresh_thread.joinable()) refresh_thread.join();
}

Element TUI::render_header() {
    return hbox(Elements{
        text(" meowmon ") | bold | color(Color::Magenta) | borderDouble,
        vbox(Elements{
            text(" Linux Resource Monitor ") | dim | color(Color::GrayLight),
            text(" https://github.com/lucy/meowmon ") | color(Color::BlueLight),
        }) | center | flex,
        text(" 🐾 ") | borderDouble,
    });
}

Element TUI::render_graph(const std::deque<double>& data, Color color) {
    return canvas([&](Canvas& c) {
        if (data.size() < 2) return;
        int width = c.width();
        int height = c.height();
        if (width <= 1 || height <= 1) return;

        for (size_t i = 1; i < data.size(); ++i) {
            int x1 = (int)((i - 1) * (width - 1) / (data.size() - 1));
            int x2 = (int)(i * (width - 1) / (data.size() - 1));

            double v1 = std::isnan(data[i - 1]) ? 0.0 : std::clamp(data[i - 1], 0.0, 100.0);
            double v2 = std::isnan(data[i]) ? 0.0 : std::clamp(data[i], 0.0, 100.0);

            int y1 = (height - 1) - (int)(v1 * (height - 1) / 100.0);
            int y2 = (height - 1) - (int)(v2 * (height - 1) / 100.0);

            // Double check bounds before drawing
            x1 = std::clamp(x1, 0, width - 1);
            x2 = std::clamp(x2, 0, width - 1);
            y1 = std::clamp(y1, 0, height - 1);
            y2 = std::clamp(y2, 0, height - 1);

            c.DrawBlockLine(x1, y1, x2, y2, color);
        }
    }) | flex | size(HEIGHT, EQUAL, 5);
}

Element TUI::render_cpu() {
    Elements core_elements;
    for (size_t i = 0; i < stats.cpu.per_core_usage.size(); ++i) {
        double usage = stats.cpu.per_core_usage[i];
        core_elements.push_back(hbox(Elements{
            text("C" + std::to_string(i)) | size(WIDTH, EQUAL, 3),
            gauge(usage / 100.0) | color(ColorByPercentage(usage)) | flex,
        }));
    }

    return window(text(" CPU [" + std::to_string((int)stats.cpu.total_usage) + "%] ") | bold | color(Color::Cyan),
        vbox(Elements{
            render_graph(stats.cpu_history, Color::Cyan),
            separator(),
            hbox(core_elements) | flex,
        })
    );
}

Element TUI::render_memory() {
    double ram_pct = (double)stats.memory.ram_used / stats.memory.ram_total * 100.0;

    return window(text(" Memory ") | bold | color(Color::Green),
        vbox(Elements{
            render_graph(stats.mem_history, Color::Green),
            separator(),
            hbox(Elements{
                text("RAM ") | size(WIDTH, EQUAL, 5),
                gauge(ram_pct / 100.0) | color(ColorByPercentage(ram_pct)) | flex,
                text(FormatBytes(stats.memory.ram_used) + "/" + FormatBytes(stats.memory.ram_total)) | size(WIDTH, EQUAL, 12),
            }),
        })
    );
}

Element TUI::render_system() {
    return window(text(" System ") | bold | color(Color::Yellow),
        vbox(Elements{
            hbox(Elements{ text("Host: ") | dim, text(stats.system.hostname) | bold | color(Color::Yellow) }),
            hbox(Elements{ text("Kern: ") | dim, text(stats.system.kernel) }),
            hbox(Elements{ text("Upt:  ") | dim, text(stats.system.uptime) }),
        })
    );
}

Element TUI::render_disks() {
    Elements disks;
    for (const auto& d : stats.disks) {
        disks.push_back(hbox(Elements{
            text(d.mountpoint) | size(WIDTH, EQUAL, 10) | dim,
            gauge(d.percent / 100.0) | color(ColorByPercentage(d.percent)) | flex,
            text(std::to_string((int)d.percent) + "%"),
        }));
    }
    return window(text(" Disks ") | bold | color(Color::White), vbox(std::move(disks)));
}

Element TUI::render_network() {
    Elements nets;
    for (const auto& n : stats.network) {
        nets.push_back(hbox(Elements{
            text(n.name) | size(WIDTH, EQUAL, 6) | bold,
            text("▼" + FormatBytes(n.rx_rate, true)) | color(Color::Green) | flex,
            text("▲" + FormatBytes(n.tx_rate, true)) | color(Color::Blue) | flex,
        }));
    }
    return window(text(" Network ") | bold | color(Color::Magenta), vbox(std::move(nets)));
}

Element TUI::render_processes() {
    Elements rows;
    rows.push_back(hbox(Elements{
        text("PID") | size(WIDTH, EQUAL, 8) | bold,
        text("USER") | size(WIDTH, EQUAL, 12) | bold,
        text("CPU%") | size(WIDTH, EQUAL, 8) | bold,
        text("MEM%") | size(WIDTH, EQUAL, 8) | bold,
        text("S") | size(WIDTH, EQUAL, 2) | bold,
        text("NAME") | flex | bold,
    }) | border | color(Color::Cyan));

    for (int i = 0; i < (int)stats.processes.size(); ++i) {
        const auto& p = stats.processes[i];

        Color state_color = Color::GrayLight;
        if (p.state == "R") state_color = Color::Green;
        else if (p.state == "S") state_color = Color::GrayDark;
        else if (p.state == "D") state_color = Color::Yellow;
        else if (p.state == "Z") state_color = Color::Red;

        auto row = hbox(Elements{
            text(std::to_string(p.pid)) | size(WIDTH, EQUAL, 8),
            text(p.user) | size(WIDTH, EQUAL, 12) | dim,
            text(std::to_string((int)p.cpu_usage)) | size(WIDTH, EQUAL, 8) | color(ColorByPercentage(p.cpu_usage)),
            text(std::to_string((int)p.mem_percent)) | size(WIDTH, EQUAL, 8) | color(ColorByPercentage(p.mem_percent)),
            text(p.state) | size(WIDTH, EQUAL, 2) | color(state_color) | bold,
            text(p.name) | flex,
        });

        if (i == selected_process) {
            row = row | bgcolor(Color::Blue) | color(Color::White) | focus;
        }
        rows.push_back(row);
    }

    return window(text(" Processes ") | bold | color(Color::Cyan),
        vbox(Elements{
            vbox(std::move(rows)) | vscroll_indicator | yframe | flex,
            hbox(Elements{
                text("Command: ") | bold | color(Color::Cyan),
                text((selected_process >= 0 && selected_process < (int)stats.processes.size()) ? stats.processes[selected_process].cmdline : "") | flex,
            }) | border | size(HEIGHT, EQUAL, 3),
        })
    );
}

void TUI::sort_processes() {
    std::sort(stats.processes.begin(), stats.processes.end(), [&](const ProcessInfo& a, const ProcessInfo& b) {
        if (sort_by == "cpu") return a.cpu_usage > b.cpu_usage;
        if (sort_by == "mem") return a.mem_percent > b.mem_percent;
        if (sort_by == "pid") return a.pid < b.pid;
        if (sort_by == "name") {
            std::string name_a = a.name;
            std::string name_b = b.name;
            std::transform(name_a.begin(), name_a.end(), name_a.begin(), ::tolower);
            std::transform(name_b.begin(), name_b.end(), name_b.begin(), ::tolower);
            return name_a < name_b;
        }
        return false;
    });
}

Color TUI::ColorByPercentage(double pct) {
    if (pct < 50.0) return Color::Green;
    if (pct < 80.0) return Color::Yellow;
    return Color::Red;
}

std::string TUI::FormatBytes(uint64_t bytes, bool rate) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB", "EB"};
    int unit = 0;
    double d_bytes = static_cast<double>(bytes);
    while (d_bytes >= 1024 && unit < 6) {
        d_bytes /= 1024;
        unit++;
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << d_bytes << " " << units[unit];
    if (rate) oss << "/s";
    return oss.str();
}

} // namespace meowmon
