# meowmon 🐾

A modern, lightweight Linux Resource Monitor for the terminal (TUI), built with C++20 and FTXUI.

`meowmon` is designed to demonstrate Linux system programming by directly interacting with kernel interfaces like `/proc` and `/sys`, avoiding external command calls.

## Features

- **CPU Monitoring**: Total and per-core usage, load average.
- **Memory Stats**: RAM and Swap usage (Total, Used, Free/Available).
- **Process Management**: Interactive process list with CPU/Memory usage, sortable by various metrics.
- **Disk Usage**: Overview of mountpoints, filesystems, and space.
- **Network Stats**: RX/TX rates per interface (Bytes and Packets).
- **System Info**: Hostname, Kernel version, Uptime.

## Prerequisites

- **Linux** (x86_64)
- **C++20 Compiler** (GCC 10+ or Clang 10+)
- **CMake** (3.14+)
- Internet connection (for fetching `FTXUI` via CMake)

## Build Instructions

```bash
git clone https://github.com/yourusername/meowmon.git
cd meowmon
cmake -S . -B build
cmake --build build
```

## Usage

Run the compiled binary:

```bash
./build/meowmon
```

### Keyboard Controls

| Key | Action |
| :--- | :--- |
| `q` | Quit application |
| `↑`/`↓` | Navigate process list |
| `k` | Kill selected process (SIGTERM) |
| `r` | Force refresh |
| `c` | Sort by CPU usage |
| `m` | Sort by Memory usage |
| `p` | Sort by PID |
| `n` | Sort by Name |

## Architecture

- **Trackers**: Each component (CPU, Memory, etc.) has a dedicated tracker that parses Linux system files.
- **Monitor**: Orchestrates the trackers and provides a unified state.
- **TUI**: Built with [FTXUI](https://github.com/ArthurSonzogni/ftxui), providing a reactive and interactive layout.

## Data Sources

- `/proc/stat`: CPU usage.
- `/proc/meminfo`: Memory usage.
- `/proc/[pid]/stat`: Individual process stats.
- `/proc/mounts` & `statvfs`: Disk information.
- `/proc/net/dev`: Network traffic.

## License

MIT License. See [LICENSE](LICENSE) for details.
