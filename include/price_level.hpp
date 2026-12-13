#pragma once
#include <cstdint>
#include <list>
#include "order.hpp"

struct PriceLevel {
    int32_t price_ticks;
    std::list<Order> orders;   // front() = oldest = matches first

    uint32_t total_qty() const {
        uint32_t sum = 0;
        for (const auto& o : orders) sum += o.qty;
        return sum;
    }
};