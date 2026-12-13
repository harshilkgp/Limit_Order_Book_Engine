#include <iostream>
#include "order_book.hpp"

int main() {
    OrderBook book;

    // Rest a sell order: 100 shares @ 10001
    book.submit_limit(Order{1, Side::Sell, 10001, 100, 1});

    // Rest a buy order: 50 shares @ 9999 (won't cross, book is empty on that side)
    book.submit_limit(Order{2, Side::Buy, 9999, 50, 2});

    int32_t bid, ask;
    if (book.best_bid(bid)) std::cout << "Best bid: " << bid << "\n";
    if (book.best_ask(ask)) std::cout << "Best ask: " << ask << "\n";

    // Now send an aggressive buy that crosses the resting sell
    auto trades = book.submit_limit(Order{3, Side::Buy, 10002, 40, 3});
    std::cout << "Trades generated: " << trades.size() << "\n";
    for (const auto& t : trades) {
        std::cout << "  " << t.qty << " @ " << t.price_ticks
                  << " (resting=" << t.resting_id << ", aggressor=" << t.aggressor_id << ")\n";
    }

    return 0;
}