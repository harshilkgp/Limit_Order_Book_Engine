#pragma once
#include <cstdint>
#include <array>
#include <unordered_map>
#include <vector>
#include <list>
#include "order.hpp"
#include "price_level.hpp"
#include "fixed_bitset.hpp"

class OrderBook {
public:
    static constexpr int32_t MIN_PRICE = 5000;
    static constexpr int32_t MAX_PRICE = 14999;
    static constexpr size_t RANGE = static_cast<size_t>(MAX_PRICE - MIN_PRICE + 1);

    OrderBook() : bid_occupied_(RANGE), ask_occupied_(RANGE) {}

    std::vector<Trade> submit_limit(const Order& order);
    bool cancel(uint64_t id);
    bool best_bid(int32_t& price_out) const;
    bool best_ask(int32_t& price_out) const;

private:
    std::array<PriceLevel, RANGE> bid_levels_;
    std::array<PriceLevel, RANGE> ask_levels_;
    FixedBitset bid_occupied_;
    FixedBitset ask_occupied_;

    struct OrderLocation {
        Side side;
        size_t index;
        std::list<Order>::iterator it;  // direct handle to the order — O(1) erase
    };
    std::unordered_map<uint64_t, OrderLocation> locations_;

    static bool price_to_index(int32_t price, size_t& index_out);
};