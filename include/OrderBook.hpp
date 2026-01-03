#pragma once
#include <map>
#include <unordered_map>
#include <vector>
#include <iostream>
#include "Order.hpp"
#include "LimitLevel.hpp"
#include "ObjectPool.hpp"
#include "Trade.hpp"

class OrderBook {
private:
    // Bids: Highest price first (std::greater)
    std::map<uint64_t, LimitLevel, std::greater<uint64_t>> bids;
    
    // Asks: Lowest price first (std::less is default, explicit for clarity)
    std::map<uint64_t, LimitLevel, std::less<uint64_t>> asks;

    // Lookup for O(1) cancellation: OrderID -> Order*
    std::unordered_map<uint64_t, Order*> order_lookup;

    // Reference to pool to release fully executed orders
    ObjectPool<Order>& pool;

public:
    explicit OrderBook(ObjectPool<Order>& p) : pool(p) {}

    // Core Matching Logic
    std::vector<Trade> matchOrder(Order* inbound) {
        std::vector<Trade> trades;
        
        // 1. Identify which side we are matching against
        // If inbound is Buy (0), we match against Asks. If Sell (1), match against Bids.
        bool is_buy = (inbound->side == 0);
        
        while (inbound->qty > 0) {
            // Check if there is any liquidity
            if (is_buy && asks.empty()) break;
            if (!is_buy && bids.empty()) break;

            // 2. Get the Best Price (Head of the map)
            // For Bids, begin() is Highest Price. For Asks, begin() is Lowest Price.
            uint64_t best_price;
            LimitLevel* level;

            if (is_buy) {
                auto it = asks.begin();
                best_price = it->first;
                level = &it->second;
                // Price Check: Buying? Must be >= Ask Price.
                if (inbound->price < best_price) break; 
            } else {
                auto it = bids.begin();
                best_price = it->first;
                level = &it->second;
                // Price Check: Selling? Must be <= Bid Price.
                if (inbound->price > best_price) break;
            }

            // 3. Traverse the LimitLevel (FIFO)
            Order* current_resting = level->head;
            while (current_resting && inbound->qty > 0) {
                
                // Calculate fill quantity
                uint32_t trade_qty = std::min(inbound->qty, current_resting->qty);

                // Generate Trade Report
                trades.push_back({
                    is_buy ? inbound->id : current_resting->id, // Buy ID
                    is_buy ? current_resting->id : inbound->id, // Sell ID
                    best_price, // Execution Price (Maker's price)
                    trade_qty
                });

                // Update Quantities
                inbound->qty -= trade_qty;
                current_resting->qty -= trade_qty;

                Order* next_order = current_resting->next; // Save next pointer

                // 4. Cleanup if Resting Order is filled
                if (current_resting->qty == 0) {
                    // Remove from Linked List
                    level->remove(current_resting);
                    
                    // Remove from Lookup Table
                    order_lookup.erase(current_resting->id);
                    
                    // Return to ObjectPool
                    current_resting->reset();
                    pool.release(current_resting);
                }

                current_resting = next_order;
            }

            // Clean up empty levels to keep the map efficient
            if (level->isEmpty()) {
                if (is_buy) asks.erase(best_price);
                else bids.erase(best_price);
            }
        }

        // 5. If inbound order still has quantity, add to Book
        if (inbound->qty > 0) {
            LimitLevel* target_level;
            if (is_buy) {
                target_level = &bids[inbound->price]; // Creates if doesn't exist
            } else {
                target_level = &asks[inbound->price];
            }
            
            target_level->append(inbound);
            order_lookup[inbound->id] = inbound;
        } else {
            // Inbound was fully filled; return it to pool immediately
            // (Unless the caller owns it; usually Gateway owns it until matched/added)
             // For this specific logic, we assume the caller handles the inbound pointer's lifecycle 
             // if it's not added to the book.
             inbound->reset();
             pool.release(inbound);
        }

        return trades;
    }

    // Cancellation Support
    bool cancelOrder(uint64_t order_id) {
        if (order_lookup.find(order_id) == order_lookup.end()) {
            return false; // Order not found
        }

        Order* o = order_lookup[order_id];
        
        // Locate the level (O(log N))
        // Note: In a flat-array optimization (Phase 1.5), this lookup would be O(1)
        if (o->side == 0) { // Buy
            bids[o->price].remove(o);
            if (bids[o->price].isEmpty()) bids.erase(o->price);
        } else { // Sell
            asks[o->price].remove(o);
            if (asks[o->price].isEmpty()) asks.erase(o->price);
        }

        order_lookup.erase(order_id);
        o->reset();
        pool.release(o);
        return true;
    }
};
