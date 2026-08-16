cmake_minimum_required(VERSION 3.14)
project(meowmon VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-fsanitize=address -g)
add_link_options(-fsanitize=address)

# FetchContent for FTXUI
include(FetchContent)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/ftxui
  GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/cpu.cpp
    src/memory.cpp
    src/process.cpp
    src/disk.cpp
    src/network.cpp
    src/system.cpp
    src/monitor.cpp
    src/tui.cpp
    src/config.cpp
)

# Executable
add_executable(meowmon src/main.cpp ${SOURCES})
target_link_libraries(meowmon PRIVATE ftxui::screen ftxui::dom ftxui::component)

# Testing
enable_testing()
add_executable(tests_meowmon tests/tests.cpp ${SOURCES})
target_include_directories(tests_meowmon PRIVATE include)
target_link_libraries(tests_meowmon PRIVATE ftxui::screen ftxui::dom ftxui::component)
add_test(NAME AllTests COMMAND tests_meowmon)
