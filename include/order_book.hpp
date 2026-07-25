#pragma once
#include <cstdint>
#include <bitset>
#include <array>
#include <unordered_map>
#include <vector>
#include "order.hpp"
#include "price_level.hpp"

class OrderBook {
public:
    // Fixed price range: index i represents price (MIN_PRICE + i).
    static constexpr int32_t MIN_PRICE = 5000;
    static constexpr int32_t MAX_PRICE = 14999;
    static constexpr size_t RANGE = static_cast<size_t>(MAX_PRICE - MIN_PRICE + 1); // 10000

    std::vector<Trade> submit_limit(const Order& order);
    bool cancel(uint64_t id);
    bool best_bid(int32_t& price_out) const;
    bool best_ask(int32_t& price_out) const;

private:
    // Flat array indexed by (price - MIN_PRICE). O(1) access instead of O(log n).
    std::array<PriceLevel, RANGE> bid_levels_;
    std::array<PriceLevel, RANGE> ask_levels_;

    // bit i set == bid_levels_[i] / ask_levels_[i] has resting orders.
    // Lets best_bid()/best_ask() do a bit-scan instead of walking every slot.
    std::bitset<RANGE> bid_occupied_;
    std::bitset<RANGE> ask_occupied_;

    struct OrderLocation {
        Side side;
        size_t index;   // array index, not raw price — avoids recomputing
    };
    std::unordered_map<uint64_t, OrderLocation> locations_;

    // Converts a real price into an array index. Returns false if out of range.
    static bool price_to_index(int32_t price, size_t& index_out);
};