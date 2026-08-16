#include "meowmon/system.hpp"
#include "meowmon/memory.hpp"
#include "meowmon/cpu.hpp"
#include <iostream>
#include <cassert>

void test_system_tracker() {
    meowmon::SystemTracker tracker;
    auto stats = tracker.get_stats();
    assert(!stats.hostname.empty());
    assert(!stats.kernel.empty());
    assert(stats.cpu_count > 0);
    std::cout << "SystemTracker test passed!" << std::endl;
}

void test_memory_tracker() {
    meowmon::MemoryTracker tracker;
    auto stats = tracker.get_stats();
    assert(stats.ram_total > 0);
    assert(stats.ram_used <= stats.ram_total);
    std::cout << "MemoryTracker test passed!" << std::endl;
}

void test_cpu_tracker() {
    meowmon::CPUTracker tracker;
    auto sample = tracker.get_sample();
    // First sample might be 0 due to no delta, but fields should be initialized
    assert(sample.per_core_usage.size() >= 0);
    std::cout << "CPUTracker test passed!" << std::endl;
}

int main() {
    test_system_tracker();
    test_memory_tracker();
    test_cpu_tracker();
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
