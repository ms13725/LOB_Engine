#pragma once
#include <vector>
#include <stdexcept>
#include <iostream>
#include "LockFreeQueue.hpp"

template <typename T>
class ObjectPool {
private:
    // The contiguous memory block
    std::vector<T> store;

    // Gateway pops (acquires), Engine pushes (releases)
    LockFreeQueue<T*> free_queue;

public:
    explicit ObjectPool(size_t size) : free_queue(nextPowerOf2(size + 1)) {
        // 1. Allocate the contiguous block
        store.resize(size);

        // 2. Fill the free queue with pointers to all objects
        // We do this on the main thread before others start, so it's safe.
        for (size_t i = 0; i < size; ++i) {
            free_queue.push(&store[i]);
        }
    }

    // Called by Gateway (Consumer of free nodes)
    T* acquire() {
        T* obj = nullptr;
        // Lock-Free Pop
        if (!free_queue.pop(obj)) {
            throw std::runtime_error("CRITICAL: ObjectPool exhausted!");
        }
        return obj;
    }

    // Called by Engine (Producer of free nodes)
    void release(T* obj) {
        // Lock-Free Push
        // In a perfect system, this never fails (queue size >= store size)
        while(!free_queue.push(obj)) {
            // Should be impossible if queue is sized correctly,
            // but we spin just in case to avoid dropping memory.
        }
    }

private:
    // Helper to satisfy the Power-of-2 requirement of the Ring Buffer
    size_t nextPowerOf2(size_t n) {
        size_t p = 1;
        while (p < n) p <<= 1;
        return p;
    }
};