#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include "order_book.hpp"

int main() {
    const int NUM_ORDERS = 1'000'000;
    const int32_t MID_PRICE = 10000;   // reference mid, in ticks
    const int32_t SPREAD = 5000;       // orders scattered +/- this many ticks

    // --- Step 1: generate synthetic orders up front (not timed) ---
    std::vector<Order> orders;
    orders.reserve(NUM_ORDERS);

    std::mt19937_64 rng(42);  // fixed seed = reproducible runs
    std::uniform_int_distribution<int32_t> price_dist(MID_PRICE - SPREAD, MID_PRICE + SPREAD);
    std::uniform_int_distribution<uint32_t> qty_dist(1, 100);
    std::uniform_int_distribution<int> side_dist(0, 1);

    for (int i = 0; i < NUM_ORDERS; ++i) {
        Order o;
        o.id = static_cast<uint64_t>(i + 1);
        o.side = side_dist(rng) == 0 ? Side::Buy : Side::Sell;
        o.price_ticks = price_dist(rng);
        o.qty = qty_dist(rng);
        o.timestamp_ns = static_cast<uint64_t>(i);
        orders.push_back(o);
    }

    // --- Step 2: run the benchmark (this part IS timed) ---
    OrderBook book;

    auto start = std::chrono::steady_clock::now();
    for (const auto& o : orders) {
        book.submit_limit(o);
    }
    auto end = std::chrono::steady_clock::now();

    double secs = std::chrono::duration<double>(end - start).count();
    double orders_per_sec = static_cast<double>(orders.size()) / secs;

    std::cout << "Submitted " << orders.size() << " orders in "
              << secs << " sec\n";
    std::cout << "Throughput: " << orders_per_sec << " orders/sec\n";

    return 0;
}