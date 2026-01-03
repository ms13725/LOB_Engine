#pragma once
#include <thread>
#include <iostream>
#include <vector>

// Platform-specific CPU affinity setting (Linux/pthread)
void pinThreadToCore(int core_id) {
#if defined(__linux__)
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    pthread_t current_thread = pthread_self();
    if (pthread_setaffinity_np(current_thread, sizeof(cpu_set_t), &cpuset) != 0) {
        std::cerr << "Error pinning thread to core " << core_id << std::endl;
    }
#else
    // Fallback for non-Linux (e.g., Windows/MacOS dev environments)
    // std::cerr << "Warning: CPU pinning not supported on this OS." << std::endl;
#endif
}