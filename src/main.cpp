#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <algorithm>

#include "Order.hpp"
#include "ObjectPool.hpp"
#include "OrderBook.hpp"
#include "LockFreeQueue.hpp"
#include "ThreadUtils.hpp"

// Global Shutdown Signal
std::atomic<bool> running(true);

// CSV Data Structure
struct CsvOrder {
    uint64_t id;
    int side;
    uint64_t price;
    uint32_t qty;
};

// Global storage for results (avoiding I/O in the hot path)
std::vector<Trade> global_trades;
std::vector<long long> global_latencies;

// CSV Loader Helper
std::vector<CsvOrder> loadOrders(const std::string& filename) {
    std::vector<CsvOrder> orders;
    std::ifstream file(filename);

    // DEBUG: Print where the code is currently looking
    if (!file.is_open()) {
        std::cerr << "CRITICAL ERROR: Could not open file: " << filename << std::endl;
        std::cerr << "Current Working Directory: "
                  << std::filesystem::current_path() << std::endl;
        return orders; // Returns empty, main() will handle exit
    }

    std::string line;
    // Skip header
    if (!std::getline(file, line)) {
        std::cerr << "Error: File is empty or could not read header." << std::endl;
        return orders;
    }

    // Read Data
    int line_count = 0;
    while (std::getline(file, line)) {
        if (line.empty()) continue; // Skip empty lines

        std::stringstream ss(line);
        std::string segment;
        std::vector<std::string> row;

        while(std::getline(ss, segment, ',')) {
            row.push_back(segment);
        }

        // Validate row structure
        if (row.size() < 4) {
            // std::cerr << "Skipping malformed line " << line_count + 2 << std::endl;
            continue;
        }

        try {
            CsvOrder o;
            o.id = std::stoull(row[0]);
            o.side = std::stoi(row[1]);
            o.price = std::stoull(row[2]);
            o.qty = (uint32_t)std::stoi(row[3]);
            orders.push_back(o);
            line_count++;
        } catch (const std::exception& e) {
            std::cerr << "Parse error on line " << line_count + 2 << ": " << e.what() << std::endl;
        }
    }

    std::cout << "Successfully loaded " << line_count << " orders." << std::endl;
    return orders;
}

// Gateway Thread (Producer)
void runGateway(ObjectPool<Order>& pool, LockFreeQueue<Order*>& queue, const std::vector<CsvOrder>& input_data) {
    pinThreadToCore(0); // Pin to Core 0

    // Iterate through the preloaded CSV data
    for (const auto& data : input_data) {
        Order* o = pool.acquire(); // O(1)
        o->id = data.id;
        o->side = (data.side == 1); // 0=Buy, 1=Sell
        o->price = data.price;
        o->qty = data.qty;

        // Push to Ring Buffer (Busy-wait if full)
        while (!queue.push(o)) {
            std::this_thread::yield();
        }
    }

    std::cout << "[Gateway] All orders pushed to queue." << std::endl;
}

// Engine Thread (Consumer)
void runEngine(OrderBook& book, LockFreeQueue<Order*>& queue) {
    pinThreadToCore(1); // Pin to Core 1

    // Pre-reserve memory to prevent allocation during the benchmark
    global_trades.reserve(50000);
    global_latencies.reserve(50000);

    Order* inbound = nullptr;

    // Spin-loop
    while (running.load(std::memory_order_relaxed)) {
        if (queue.pop(inbound)) {

            // --- CRITICAL PATH START ---
            // Measure strict execution time of the matching logic
            auto start = std::chrono::high_resolution_clock::now(); //

            auto trades = book.matchOrder(inbound);

            auto end = std::chrono::high_resolution_clock::now();
            // --- CRITICAL PATH END ---

            // Store Metrics (In a real HFT system, this logging would be offloaded)
            long long nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            global_latencies.push_back(nanos);

            if (!trades.empty()) {
                global_trades.insert(global_trades.end(), trades.begin(), trades.end());
            }
        } else {
             // Busy spin - No sleep allowed in the hot path
             // std::atomic_thread_fence(std::memory_order_acquire); // Optional CPU relax
        }
    }
}

int main() {
    // 1. Load Data
    std::cout << "Loading orders.csv..." << std::endl;
    auto data = loadOrders("data/orders.csv");
    if (data.empty()) {
        std::cerr << "Error: No orders found. Run data_generator.py first!" << std::endl;
        return 1;
    }

    // 2. Init Infrastructure
    // Pool size = CSV size + buffer
    ObjectPool<Order> pool(data.size() + 2000);
    OrderBook book(pool);
    LockFreeQueue<Order*> queue(4096); // Must be power of 2

    // 3. Start Engine (Consumer)
    std::cout << "Starting Engine..." << std::endl;
    std::thread engineThread(runEngine, std::ref(book), std::ref(queue));

    // 4. Start Gateway (Producer)
    // This immediately starts blasting orders into the queue
    std::thread gatewayThread(runGateway, std::ref(pool), std::ref(queue), std::ref(data));

    // Wait for Gateway to finish sending
    gatewayThread.join();

    // 5. Drain Phase
    // Wait for the Engine to process the backlog in the queue
    int waits = 0;
    while (global_latencies.size() < data.size() && waits < 100) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        waits++;
    }

    // Stop the Engine thread
    running = false;
    engineThread.join();

    // 6. Export Results
    std::cout << "Exporting results..." << std::endl;

    // Sort trades for deterministic comparison against Golden Model
    std::sort(global_trades.begin(), global_trades.end(), [](const Trade& a, const Trade& b) {
        if (a.buy_order_id != b.buy_order_id) return a.buy_order_id < b.buy_order_id;
        return a.sell_order_id < b.sell_order_id;
    });

    std::ofstream trade_file("data/actual_trades.csv");
    trade_file << "buy_id,sell_id,price,qty\n";
    for (const auto& t : global_trades) {
        trade_file << t.buy_order_id << "," << t.sell_order_id << "," << t.price << "," << t.qty << "\n";
    }

    std::ofstream lat_file("data/latencies.csv");
    for (auto lat : global_latencies) {
        lat_file << lat << "\n";
    }

    std::cout << "Complete. Processed " << global_latencies.size() << " orders." << std::endl;
    return 0;
}