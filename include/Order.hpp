#pragma once
#include <cstdint>
#include <cstddef> // for size_t

// Aligned to 64 bytes to match typical CPU cache lines
struct alignas(64) Order {
    uint64_t id;       // Unique Order ID
    uint64_t price;    // Integer-based price (e.g., 10050 = $100.50)
    uint32_t qty;      // Quantity
    bool side;         // 0 = Buy, 1 = Sell

    // Intrusive Pointers for the Doubly Linked List
    // These allow the Order to live in the LimitLevel list without external nodes.
    Order* next = nullptr;
    Order* prev = nullptr;

    void reset() {
        id = 0;
        price = 0;
        qty = 0;
        side = false;
        next = nullptr;
        prev = nullptr;
    }
};
