#pragma once
#include "Order.hpp"

class LimitLevel {
public:
    Order* head = nullptr;
    Order* tail = nullptr;
    uint64_t count = 0; // Number of orders at this level

    // Append to tail (New orders go to back of queue) - O(1)
    void append(Order* order) {
        if (!head) {
            head = order;
            tail = order;
            order->next = nullptr;
            order->prev = nullptr;
        } else {
            tail->next = order;
            order->prev = tail;
            order->next = nullptr;
            tail = order;
        }
        count++;
    }

    // Remove specific order (Cancellation or Full Execution) - O(1)
    void remove(Order* order) {
        if (order->prev) {
            order->prev->next = order->next;
        } else {
            // It was the head
            head = order->next;
        }

        if (order->next) {
            order->next->prev = order->prev;
        } else {
            // It was the tail
            tail = order->prev;
        }
        
        count--;
    }
    
    bool isEmpty() const {
        return head == nullptr;
    }
};
