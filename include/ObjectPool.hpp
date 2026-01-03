// #pragma once
// #include <vector>
// #include <stdexcept>
// #include <iostream>
//
// template <typename T>
// class ObjectPool {
// private:
//     // Contiguous block of memory for all objects
//     std::vector<T> store;
//
//     // Stack of pointers to available objects
//     std::vector<T*> free_list;
//
// public:
//     // Constructor: Pre-allocates memory at system startup
//     explicit ObjectPool(size_t size) {
//         // Reserve memory to prevent re-allocation during setup
//         store.resize(size);
//         free_list.reserve(size);
//
//         // Fill the free list with pointers to the contiguous block
//         for (size_t i = 0; i < size; ++i) {
//             free_list.push_back(&store[i]);
//         }
//     }
//
//     // O(1) Acquire: Get an object from the pool
//     T* acquire() {
//         if (free_list.empty()) {
//             // Critical failure if pool is exhausted
//             throw std::runtime_error("CRITICAL: ObjectPool exhausted!");
//         }
//
//         // Pop from the end (hot cache)
//         T* obj = free_list.back();
//         free_list.pop_back();
//
//         return obj;
//     }
//
//     // O(1) Release: Return an object to the pool
//     void release(T* obj) {
//         free_list.push_back(obj);
//     }
//
//     // Helper for diagnostics
//     size_t available() const {
//         return free_list.size();
//     }
// };

//LOCKS VERSIION----------------
// #pragma once
// #include <vector>
// #include <stdexcept>
// #include <mutex> // Required for thread safety
//
// template <typename T>
// class ObjectPool {
// private:
//     std::vector<T> store;
//     std::vector<T*> free_list;
//     std::mutex pool_mutex; // Mutex to protect the free_list
//
// public:
//     explicit ObjectPool(size_t size) {
//         store.resize(size);
//         free_list.reserve(size);
//         for (size_t i = 0; i < size; ++i) {
//             free_list.push_back(&store[i]);
//         }
//     }
//
//     T* acquire() {
//         std::lock_guard<std::mutex> lock(pool_mutex); // Lock logic
//         if (free_list.empty()) {
//             throw std::runtime_error("CRITICAL: ObjectPool exhausted!");
//         }
//         T* obj = free_list.back();
//         free_list.pop_back();
//         return obj;
//     }
//
//     void release(T* obj) {
//         std::lock_guard<std::mutex> lock(pool_mutex); // Lock logic
//         free_list.push_back(obj);
//     }
//
//     // Helper for diagnostics
//     size_t available() const
//     {
//         return free_list.size();
//     }
// };


//LOCK FREE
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