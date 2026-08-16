#include "meowmon/tui.hpp"
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/dom/elements.hpp>
#include <iomanip>
#include <sstream>
#include <thread>
#include <algorithm>

namespace meowmon {

using namespace ftxui;

TUI::TUI(Monitor& m) : monitor(m) {
    stats = monitor.update();
}

void TUI::run() {
    auto screen = ScreenInteractive::Fullscreen();

    auto component = CatchEvent(Renderer([&] {
        stats = monitor.update();
        sort_processes();

        auto main_layout = vbox({
            hbox({
                render_system() | flex,
                render_cpu() | flex,
            }),
            hbox({
                render_memory() | flex,
                render_network() | flex,
                render_disks() | flex,
            }),
            render_processes() | flex,
            hbox({
                text(" q:Quit  k:Kill  r:Refresh  c:SortCPU  m:SortMem  p:SortPID  n:SortName ") | border,
            })
        });

        return main_layout;
    }), [&](Event event) {
        if (event == Event::Character('q')) {
            screen.ExitLoopClosure()();
            return true;
        }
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
                monitor.kill_process(stats.processes[selected_process].pid);
            }
            return true;
        }

        return false;
    });

    std::atomic<bool> refresh_ui = true;
    std::thread refresh_thread([&] {
        while (refresh_ui) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            screen.PostEvent(Event::Custom);
        }
    });

    screen.Loop(component);
    refresh_ui = false;
    refresh_thread.join();
}

Element TUI::render_cpu() {
    Elements cores;
    for (size_t i = 0; i < stats.cpu.per_core_usage.size(); ++i) {
        cores.push_back(hbox({
            text("CPU" + std::to_string(i) + " ") | size(WIDTH, CONSTRAINT, 6),
            gauge(stats.cpu.per_core_usage[i] / 100.0) | flex,
            text(std::to_string((int)stats.cpu.per_core_usage[i]) + "%") | size(WIDTH, CONSTRAINT, 4),
        }));
    }

    return window(text(" CPU Usage [" + std::to_string((int)stats.cpu.total_usage) + "%] "),
        vbox(std::move(cores))
    );
}

Element TUI::render_memory() {
    auto to_gb = [](uint64_t bytes) {
        return (double)bytes / (1024.0 * 1024.0 * 1024.0);
    };

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << to_gb(stats.memory.ram_used) << "/" << to_gb(stats.memory.ram_total) << " GB";

    return window(text(" Memory "),
        vbox({
            hbox({
                text("RAM  "),
                gauge((double)stats.memory.ram_used / stats.memory.ram_total) | flex,
                text(oss.str()),
            }),
            hbox({
                text("Swap "),
                gauge(stats.memory.swap_total > 0 ? (double)stats.memory.swap_used / stats.memory.swap_total : 0) | flex,
                text(std::to_string(stats.memory.swap_used / (1024*1024)) + "/" + std::to_string(stats.memory.swap_total / (1024*1024)) + " MB"),
            })
        })
    );
}

Element TUI::render_system() {
    return window(text(" System "),
        vbox({
            hbox({ text("Hostname: "), text(stats.system.hostname) | bold }),
            hbox({ text("Kernel:   "), text(stats.system.kernel) }),
            hbox({ text("Uptime:   "), text(stats.system.uptime) }),
            hbox({ text("Load:     "), text(std::to_string(stats.system.load_avg[0]) + " " + std::to_string(stats.system.load_avg[1]) + " " + std::to_string(stats.system.load_avg[2])) }),
        })
    );
}

Element TUI::render_disks() {
    Elements disks;
    for (const auto& d : stats.disks) {
        disks.push_back(hbox({
            text(d.mountpoint) | size(WIDTH, CONSTRAINT, 10),
            gauge(d.percent / 100.0) | flex,
            text(std::to_string((int)d.percent) + "%"),
        }));
    }
    return window(text(" Disks "), vbox(std::move(disks)));
}

Element TUI::render_network() {
    Elements nets;
    for (const auto& n : stats.network) {
        if (n.name == "lo") continue;
        auto to_kb = [](double bytes) { return bytes / 1024.0; };
        nets.push_back(hbox({
            text(n.name) | size(WIDTH, CONSTRAINT, 8),
            text("RX: " + std::to_string((int)to_kb(n.rx_rate)) + " KB/s") | size(WIDTH, CONSTRAINT, 15),
            text("TX: " + std::to_string((int)to_kb(n.tx_rate)) + " KB/s") | size(WIDTH, CONSTRAINT, 15),
        }));
    }
    return window(text(" Network "), vbox(std::move(nets)));
}

Element TUI::render_processes() {
    Elements rows;
    rows.push_back(hbox({
        text("PID") | size(WIDTH, CONSTRAINT, 8) | bold,
        text("USER") | size(WIDTH, CONSTRAINT, 12) | bold,
        text("CPU%") | size(WIDTH, CONSTRAINT, 8) | bold,
        text("MEM%") | size(WIDTH, CONSTRAINT, 8) | bold,
        text("STATE") | size(WIDTH, CONSTRAINT, 6) | bold,
        text("NAME") | flex | bold,
    }) | border);

    for (int i = 0; i < (int)stats.processes.size(); ++i) {
        const auto& p = stats.processes[i];
        auto row = hbox({
            text(std::to_string(p.pid)) | size(WIDTH, CONSTRAINT, 8),
            text(p.user) | size(WIDTH, CONSTRAINT, 12),
            text(std::to_string((int)p.cpu_usage)) | size(WIDTH, CONSTRAINT, 8),
            text(std::to_string((int)p.mem_percent)) | size(WIDTH, CONSTRAINT, 8),
            text(p.state) | size(WIDTH, CONSTRAINT, 6),
            text(p.name) | flex,
        });
        if (i == selected_process) {
            row = row | inverted | focus;
        }
        rows.push_back(row);
    }

    return window(text(" Processes (Sort: " + sort_by + ") "),
        vbox(std::move(rows)) | vscroll_indicator | yframe | flex
    );
}

void TUI::sort_processes() {
    std::sort(stats.processes.begin(), stats.processes.end(), [&](const ProcessInfo& a, const ProcessInfo& b) {
        if (sort_by == "cpu") return a.cpu_usage > b.cpu_usage;
        if (sort_by == "mem") return a.mem_percent > b.mem_percent;
        if (sort_by == "pid") return a.pid < b.pid;
        if (sort_by == "name") return a.name < b.name;
        return false;
    });
}

} // namespace meowmon
