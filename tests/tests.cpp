#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>

// Include your project headers
#include "Order.hpp"
#include "ObjectPool.hpp"
#include "LockFreeQueue.hpp"
#include "OrderBook.hpp"

// 1. UNIT TESTS: Memory Infrastructure

// Verify ObjectPool handles acquire/release correctly
TEST(ObjectPoolTest, AcquireReleaseCycle) {
    const size_t POOL_SIZE = 16;
    ObjectPool<Order> pool(POOL_SIZE);

    // 1. Exhaust the pool
    std::vector<Order*> acquired;
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        ASSERT_NO_THROW({
            Order* o = pool.acquire();
            ASSERT_NE(o, nullptr);
            acquired.push_back(o);
        });
    }

    // 2. Verify exhaustion
    ASSERT_THROW(pool.acquire(), std::runtime_error);

    // 3. Release half
    for (size_t i = 0; i < POOL_SIZE / 2; ++i) {
        pool.release(acquired[i]);
    }

    // 4. Verify re-acquire works
    for (size_t i = 0; i < POOL_SIZE / 2; ++i) {
        ASSERT_NO_THROW(pool.acquire());
    }
}

// Verify Memory Alignment
TEST(MemoryTest, CacheLineAlignment) {
    // Order struct must be 64 bytes to match cache line
    ASSERT_EQ(sizeof(Order), 64);
    ASSERT_EQ(alignof(Order), 64);
}

// 2. UNIT TESTS: Lock-Free Queue

// Verify basic FIFO property
TEST(LockFreeQueueTest, BasicFifo) {
    LockFreeQueue<int> queue(8); // Size 8 (Power of 2)

    ASSERT_TRUE(queue.push(10));
    ASSERT_TRUE(queue.push(20));

    int val;
    ASSERT_TRUE(queue.pop(val));
    EXPECT_EQ(val, 10);
    ASSERT_TRUE(queue.pop(val));
    EXPECT_EQ(val, 20);

    ASSERT_FALSE(queue.pop(val)); // Empty
}

// Verify Buffer Wraparound Logic
TEST(LockFreeQueueTest, Wraparound) {
    LockFreeQueue<int> queue(4);
    // Fill, Empty, Fill again to force index wrapping
    for(int i=0; i<100; ++i) {
        ASSERT_TRUE(queue.push(i));
        int val;
        ASSERT_TRUE(queue.pop(val));
        ASSERT_EQ(val, i);
    }
}

// 3. UNIT TESTS: Matching Logic

class OrderBookTest : public ::testing::Test {
protected:
    ObjectPool<Order> pool;
    OrderBook book;

    OrderBookTest() : pool(100), book(pool) {}

    // Helper to create order
    Order* createOrder(uint64_t id, bool side, uint64_t price, uint32_t qty) {
        Order* o = pool.acquire();
        o->id = id;
        o->side = side;
        o->price = price;
        o->qty = qty;
        return o;
    }
};

TEST_F(OrderBookTest, SimpleMatch) {
    // 1. Add Sell: 100 @ 100.00
    book.matchOrder(createOrder(1, 1, 10000, 100));

    // 2. Add Buy: 50 @ 100.00 (Matches)
    auto trades = book.matchOrder(createOrder(2, 0, 10000, 50));

    ASSERT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].buy_order_id, 2);
    EXPECT_EQ(trades[0].sell_order_id, 1);
    EXPECT_EQ(trades[0].qty, 50);
}

TEST_F(OrderBookTest, PricePriority) {
    // Add two Sells: one expensive ($101), one cheap ($100)
    book.matchOrder(createOrder(1, 1, 10100, 100));
    book.matchOrder(createOrder(2, 1, 10000, 100));

    // Buy should match the CHEAPER one first (ID 2 @ $100)
    auto trades = book.matchOrder(createOrder(3, 0, 10200, 50));

    ASSERT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].sell_order_id, 2);
    EXPECT_EQ(trades[0].price, 10000); // Matches at Maker's price
}

TEST_F(OrderBookTest, PartialFillAndResidual) {
    // Sell 100
    book.matchOrder(createOrder(1, 1, 10000, 100));

    // Buy 150 (Should consume all 100, leave 50 on book)
    book.matchOrder(createOrder(2, 0, 10000, 150));

    // Verify residual by adding another Sell
    auto trades2 = book.matchOrder(createOrder(3, 1, 10000, 50));
    ASSERT_EQ(trades2.size(), 1);
    EXPECT_EQ(trades2[0].buy_order_id, 2); // Should match the residual Buy ID 2
    EXPECT_EQ(trades2[0].qty, 50);
}

// 4. CONCURRENCY STRESS TEST

// Verify the ObjectPool is thread-safe
TEST(ConcurrencyTest, ThreadSafeObjectPool) {
    const int NUM_ITEMS = 50000;
    ObjectPool<Order> pool(NUM_ITEMS + 1000);
    std::atomic<int> acquired_count(0);
    std::atomic<bool> running(true);

    // Thread 1: Allocator (Simulates Gateway)
    std::thread t1([&]() {
        while(running) {
            try {
                Order* o = pool.acquire();
                o->id = 1;
                ++acquired_count;
                pool.release(o);
            } catch (...) { /* spin */ }
        }
    });

    // Thread 2: Allocator (Simulates Engine)
    std::thread t2([&]() {
        while(running) {
            try {
                Order* o = pool.acquire();
                o->id = 2;
                ++acquired_count;
                pool.release(o);
            } catch (...) { /* spin */ }
        }
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    running = false;
    t1.join();
    t2.join();

    std::cout << "Concurrent Ops: " << acquired_count.load() << std::endl;
    // If we crash or segfault here, the lock-free pool is broken
    ASSERT_GT(acquired_count.load(), 1000);
}