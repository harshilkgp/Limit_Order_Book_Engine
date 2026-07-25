#pragma once
#include <cstdint>
#include <deque>
#include "order.hpp"

// One price point in the book. Holds every resting order at that exact
// price, in arrival order (FIFO) — this is what "price-time priority"
// means: orders at a better price match first; at the same price,
// earlier orders match first.
struct PriceLevel {
    int32_t price_ticks;
    std::deque<Order> orders;   // front() = oldest = matches first

    uint32_t total_qty() const {
        uint32_t sum = 0;
        for (const auto& o : orders) sum += o.qty;
        return sum;
    }
};