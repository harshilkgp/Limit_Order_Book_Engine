#pragma once
#include <cstdint>

enum class Side : uint8_t { Buy = 0, Sell = 1 };
enum class OrderType : uint8_t { Limit, Market, Cancel };

struct Order {
    uint64_t id;
    Side side;
    int32_t price_ticks;
    uint32_t qty;
    uint64_t timestamp_ns;
};

struct Trade {
    uint64_t resting_id;
    uint64_t aggressor_id;
    int32_t price_ticks;
    uint32_t qty;
    uint64_t timestamp_ns;
};