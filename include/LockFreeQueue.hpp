#pragma once
#include <vector>
#include <atomic>
#include <thread>

template <typename T>
class LockFreeQueue {
private:
    std::vector<T> buffer;
    size_t capacity;
    size_t mask; // Optimization for modulo operations

    // Align to cache line (64 bytes) to prevent false sharing between head and tail
    alignas(64) std::atomic<size_t> head; // Consumer index
    alignas(64) std::atomic<size_t> tail; // Producer index

public:
    explicit LockFreeQueue(size_t size) : capacity(size), head(0), tail(0) {
        // Enforce power of 2 for bitwise optimization
        if ((size & (size - 1)) != 0) {
            throw std::invalid_argument("Queue capacity must be a power of 2");
        }
        buffer.resize(capacity);
        mask = capacity - 1;
    }

    // Producer: Push data (Lock-Free)
    bool push(const T& item) {
        size_t t = tail.load(std::memory_order_relaxed);
        size_t h = head.load(std::memory_order_acquire);

        // Check if full (tail + 1 == head wraps around)
        if (((t + 1) & mask) == (h & mask)) {
            return false; // Queue is full
        }

        buffer[t & mask] = item;

        // Release ordering ensures consumer sees the data AFTER index update
        tail.store(t + 1, std::memory_order_release);
        return true;
    }

    // Consumer: Pop data (Lock-Free)
    bool pop(T& item) {
        size_t h = head.load(std::memory_order_relaxed);
        size_t t = tail.load(std::memory_order_acquire); // Acquire ensures we see data written by producer

        // Check if empty
        if (h == t) {
            return false;
        }

        item = buffer[h & mask];

        // Release not strictly needed for head, but good for sync consistency
        head.store(h + 1, std::memory_order_release);
        return true;
    }
};