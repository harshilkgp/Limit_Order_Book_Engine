#include "order_book.hpp"

bool OrderBook::price_to_index(int32_t price, size_t& index_out) {
    if (price < MIN_PRICE || price > MAX_PRICE) return false;
    index_out = static_cast<size_t>(price - MIN_PRICE);
    return true;
}

bool OrderBook::best_bid(int32_t& price_out) const {
    if (bid_occupied_.none()) return false;
    // Find the HIGHEST set bit — best bid = highest resting buy price.
    for (size_t i = RANGE; i-- > 0; ) {
        if (bid_occupied_[i]) {
            price_out = static_cast<int32_t>(i) + MIN_PRICE;
            return true;
        }
    }
    return false;
}

bool OrderBook::best_ask(int32_t& price_out) const {
    if (ask_occupied_.none()) return false;
    // Find the LOWEST set bit — best ask = lowest resting sell price.
    for (size_t i = 0; i < RANGE; ++i) {
        if (ask_occupied_[i]) {
            price_out = static_cast<int32_t>(i) + MIN_PRICE;
            return true;
        }
    }
    return false;
}

std::vector<Trade> OrderBook::submit_limit(const Order& order_in) {
    std::vector<Trade> trades;
    Order incoming = order_in;

    size_t incoming_index;
    if (!price_to_index(incoming.price_ticks, incoming_index)) {
        return trades;  // price out of the fixed range — reject silently, no-op
    }

    if (incoming.side == Side::Buy) {
        // Match against asks, from the lowest occupied index upward,
        // while that index's price is <= what the buyer will pay.
        for (size_t i = 0; i < RANGE && incoming.qty > 0; ++i) {
            if (!ask_occupied_[i]) continue;
            if (i > incoming_index) break;  // ask price too high, stop matching

            PriceLevel& level = ask_levels_[i];
            while (!level.orders.empty() && incoming.qty > 0) {
                Order& resting = level.orders.front();
                uint32_t fill_qty = std::min(incoming.qty, resting.qty);

                trades.push_back(Trade{
                    resting.id, incoming.id, resting.price_ticks,
                    fill_qty, incoming.timestamp_ns
                });

                incoming.qty -= fill_qty;
                resting.qty -= fill_qty;

                if (resting.qty == 0) {
                    locations_.erase(resting.id);
                    level.orders.pop_front();
                }
            }

            if (level.orders.empty()) {
                ask_occupied_[i] = false;  // level drained — clear the bit
            }
        }

        if (incoming.qty > 0) {
            PriceLevel& level = bid_levels_[incoming_index];
            level.price_ticks = incoming.price_ticks;
            level.orders.push_back(incoming);
            bid_occupied_[incoming_index] = true;
            locations_[incoming.id] = OrderLocation{Side::Buy, incoming_index};
        }

    } else {
        // Sell side: match against bids, from the HIGHEST occupied index
        // downward, while that index's price is >= what the seller wants.
        for (size_t i = RANGE; i-- > 0 && incoming.qty > 0; ) {
            if (!bid_occupied_[i]) continue;
            if (i < incoming_index) break;  // bid price too low, stop matching

            PriceLevel& level = bid_levels_[i];
            while (!level.orders.empty() && incoming.qty > 0) {
                Order& resting = level.orders.front();
                uint32_t fill_qty = std::min(incoming.qty, resting.qty);

                trades.push_back(Trade{
                    resting.id, incoming.id, resting.price_ticks,
                    fill_qty, incoming.timestamp_ns
                });

                incoming.qty -= fill_qty;
                resting.qty -= fill_qty;

                if (resting.qty == 0) {
                    locations_.erase(resting.id);
                    level.orders.pop_front();
                }
            }

            if (level.orders.empty()) {
                bid_occupied_[i] = false;
            }
        }

        if (incoming.qty > 0) {
            PriceLevel& level = ask_levels_[incoming_index];
            level.price_ticks = incoming.price_ticks;
            level.orders.push_back(incoming);
            ask_occupied_[incoming_index] = true;
            locations_[incoming.id] = OrderLocation{Side::Sell, incoming_index};
        }
    }

    return trades;
}

bool OrderBook::cancel(uint64_t id) {
    auto loc_it = locations_.find(id);
    if (loc_it == locations_.end()) return false;

    size_t index = loc_it->second.index;

    if (loc_it->second.side == Side::Buy) {
        PriceLevel& level = bid_levels_[index];
        auto& orders = level.orders;
        for (auto o_it = orders.begin(); o_it != orders.end(); ++o_it) {
            if (o_it->id == id) { orders.erase(o_it); break; }
        }
        if (orders.empty()) bid_occupied_[index] = false;
    } else {
        PriceLevel& level = ask_levels_[index];
        auto& orders = level.orders;
        for (auto o_it = orders.begin(); o_it != orders.end(); ++o_it) {
            if (o_it->id == id) { orders.erase(o_it); break; }
        }
        if (orders.empty()) ask_occupied_[index] = false;
    }

    locations_.erase(loc_it);
    return true;
}