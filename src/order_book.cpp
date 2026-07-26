#include "order_book.hpp"

bool OrderBook::price_to_index(int32_t price, size_t& index_out) {
    if (price < MIN_PRICE || price > MAX_PRICE) return false;
    index_out = static_cast<size_t>(price - MIN_PRICE);
    return true;
}

bool OrderBook::best_bid(int32_t& price_out) const {
    size_t idx = bid_occupied_.find_prev_set(RANGE - 1);
    if (idx == static_cast<size_t>(-1)) return false;
    price_out = static_cast<int32_t>(idx) + MIN_PRICE;
    return true;
}

bool OrderBook::best_ask(int32_t& price_out) const {
    size_t idx = ask_occupied_.find_next_set(0);
    if (idx >= RANGE) return false;
    price_out = static_cast<int32_t>(idx) + MIN_PRICE;
    return true;
}

std::vector<Trade> OrderBook::submit_limit(const Order& order_in) {
    std::vector<Trade> trades;
    Order incoming = order_in;

    size_t incoming_index;
    if (!price_to_index(incoming.price_ticks, incoming_index)) {
        return trades;
    }

    if (incoming.side == Side::Buy) {
        // Jump directly between occupied ask levels instead of scanning one by one.
        size_t i = ask_occupied_.find_next_set(0);
        while (i < RANGE && incoming.qty > 0 && i <= incoming_index) {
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
                ask_occupied_.clear(i);
            }

            i = ask_occupied_.find_next_set(i + 1);
        }

        if (incoming.qty > 0) {
            PriceLevel& level = bid_levels_[incoming_index];
            level.price_ticks = incoming.price_ticks;
            level.orders.push_back(incoming);
            bid_occupied_.set(incoming_index);
            locations_[incoming.id] = OrderLocation{Side::Buy, incoming_index};
        }

    } else {
        // Jump directly between occupied bid levels, scanning downward.
        size_t i = bid_occupied_.find_prev_set(RANGE - 1);
        while (i != static_cast<size_t>(-1) && incoming.qty > 0 && i >= incoming_index) {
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
                bid_occupied_.clear(i);
            }

            if (i == 0) break;  // avoid underflow before calling find_prev_set(i - 1)
            i = bid_occupied_.find_prev_set(i - 1);
        }

        if (incoming.qty > 0) {
            PriceLevel& level = ask_levels_[incoming_index];
            level.price_ticks = incoming.price_ticks;
            level.orders.push_back(incoming);
            ask_occupied_.set(incoming_index);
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
        if (orders.empty()) bid_occupied_.clear(index);
    } else {
        PriceLevel& level = ask_levels_[index];
        auto& orders = level.orders;
        for (auto o_it = orders.begin(); o_it != orders.end(); ++o_it) {
            if (o_it->id == id) { orders.erase(o_it); break; }
        }
        if (orders.empty()) ask_occupied_.clear(index);
    }

    locations_.erase(loc_it);
    return true;
}