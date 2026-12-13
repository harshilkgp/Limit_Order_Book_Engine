#include <iostream>
#include <thread>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <atomic>
#include <memory>
#include "order_book.hpp"
#include "spsc_ring_buffer.hpp"

struct TimedOrder {
    Order order;
    std::chrono::steady_clock::time_point enqueued_at;
};

int main() {
    const int NUM_ORDERS = 1'000'000;
    const int WARMUP_ORDERS = 10'000;  // excluded from percentile stats
    const int32_t MID_PRICE = 10000;
    const int32_t SPREAD = 5000;

    // Target rate: below measured single-threaded engine throughput
    // (~2.79M orders/sec from bench_book.exe), so the queue doesn't
    // perpetually back up. Models a realistic feed rate.
    const double TARGET_ORDERS_PER_SEC = 2'000'000.0;
    const auto INTER_ARRIVAL = std::chrono::duration<double>(1.0 / TARGET_ORDERS_PER_SEC);

    auto ring_ptr = std::make_unique<SPSCRingBuffer<TimedOrder, 1 << 16>>();
    auto& ring = *ring_ptr;

    std::vector<double> latencies_us;
    latencies_us.reserve(NUM_ORDERS);

    std::atomic<bool> producer_done{false};

    // Producer thread: paces orders via spin-wait (microsecond precision;
    // OS sleep_until can't reliably hit this granularity), timestamps each
    // one, pushes into the ring buffer.
    std::thread producer([&]() {
        std::mt19937_64 rng(42);
        std::uniform_int_distribution<int32_t> price_dist(MID_PRICE - SPREAD, MID_PRICE + SPREAD);
        std::uniform_int_distribution<uint32_t> qty_dist(1, 100);
        std::uniform_int_distribution<int> side_dist(0, 1);

        auto next_send_time = std::chrono::steady_clock::now();

        for (int i = 0; i < NUM_ORDERS; ++i) {
            TimedOrder t;
            t.order.id = static_cast<uint64_t>(i + 1);
            t.order.side = side_dist(rng) == 0 ? Side::Buy : Side::Sell;
            t.order.price_ticks = price_dist(rng);
            t.order.qty = qty_dist(rng);
            t.order.timestamp_ns = static_cast<uint64_t>(i);

            // Spin-wait instead of sleep_until: OS scheduler granularity
            // (~1-15ms on Windows) can't reliably hit microsecond pacing.
            // Busy-waiting trades CPU usage for timing precision — standard
            // practice in latency benchmarking.
            while (std::chrono::steady_clock::now() < next_send_time) {
                // spin
            }

            t.enqueued_at = std::chrono::steady_clock::now();

            while (!ring.push(t)) {
                std::this_thread::yield();  // ring full — back off briefly
            }

            next_send_time += std::chrono::duration_cast<std::chrono::steady_clock::duration>(INTER_ARRIVAL);
        }
        producer_done.store(true, std::memory_order_release);
    });

    // Consumer thread: pops, matches, records per-order latency.
    std::thread consumer([&]() {
        OrderBook book;
        TimedOrder t;
        int processed = 0;

        while (processed < NUM_ORDERS) {
            if (!ring.pop(t)) {
                if (!producer_done.load(std::memory_order_acquire)) continue;
                // The producer may have published its last item between the
                // first pop and the done flag. Process that item if present.
                if (!ring.pop(t)) break;
            }
                book.submit_limit(t.order);
                auto now = std::chrono::steady_clock::now();
                double us = std::chrono::duration<double, std::micro>(now - t.enqueued_at).count();

                if (processed >= WARMUP_ORDERS) {
                    latencies_us.push_back(us);
                }
                ++processed;
        }
    });

    producer.join();
    consumer.join();

    if (latencies_us.size() != static_cast<size_t>(NUM_ORDERS - WARMUP_ORDERS)) {
        std::cerr << "Incomplete benchmark sample count\n";
        return 1;
    }

    std::sort(latencies_us.begin(), latencies_us.end());

    auto percentile = [&](double p) {
        size_t idx = static_cast<size_t>(p * latencies_us.size());
        if (idx >= latencies_us.size()) idx = latencies_us.size() - 1;
        return latencies_us[idx];
    };

    std::cout << "Processed " << (latencies_us.size() + WARMUP_ORDERS) << " orders ("
              << latencies_us.size() << " measured after warmup)\n";
    std::cout << "Target rate: " << TARGET_ORDERS_PER_SEC << " orders/sec\n";
    std::cout << "p50:   " << percentile(0.50) << " us\n";
    std::cout << "p99:   " << percentile(0.99) << " us\n";
    std::cout << "p99.9: " << percentile(0.999) << " us\n";
    std::cout << "max:   " << latencies_us.back() << " us\n";

    return 0;
}
