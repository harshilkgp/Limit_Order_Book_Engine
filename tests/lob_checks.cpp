#include <iostream>
#include <memory>
#include <stdexcept>
#include "order_book.hpp"
#include "spsc_ring_buffer.hpp"

void check(bool passed, const char* message) {
    if (!passed) throw std::runtime_error(message);
}

int main() {
    auto book = std::make_unique<OrderBook>();
    int32_t price = 0;
    check(!book->best_bid(price) && !book->best_ask(price), "empty quotes");
    book->submit_limit({1, Side::Sell, 10000, 5, 0});
    book->submit_limit({2, Side::Sell, 10000, 4, 1});
    book->submit_limit({3, Side::Sell, 10001, 7, 2});
    auto trades = book->submit_limit({4, Side::Buy, 10001, 10, 3});
    check(trades.size() == 3, "cross multiple resting orders");
    check(trades[0].resting_id == 1 && trades[0].qty == 5, "first resting order FIFO");
    check(trades[1].resting_id == 2 && trades[1].qty == 4, "second resting order FIFO");
    check(trades[2].resting_id == 3 && trades[2].qty == 1 && trades[2].price_ticks == 10001, "partial fill at resting price");
    check(!book->cancel(1) && book->cancel(3) && !book->cancel(3), "cancel filled, live, missing");
    check(!book->best_ask(price), "cancel clears last ask");
    book->submit_limit({5, Side::Buy, OrderBook::MIN_PRICE, 2, 4});
    book->submit_limit({6, Side::Buy, OrderBook::MIN_PRICE+1, 3, 5});
    check(book->best_bid(price) && price == OrderBook::MIN_PRICE+1, "best bid");
    trades = book->submit_limit({7, Side::Sell, OrderBook::MIN_PRICE, 4, 6});
    check(trades.size() == 2 && trades[0].resting_id == 6 && trades[1].qty == 1, "sell matches highest price first");
    check(book->cancel(5), "cancel partial remainder");
    book->submit_limit({8, Side::Sell, OrderBook::MAX_PRICE, 2, 7});
    check(book->best_ask(price) && price == OrderBook::MAX_PRICE, "upper price boundary");
    book->submit_limit({9, Side::Buy, OrderBook::MAX_PRICE+1, 5, 8});
    check(!book->cancel(9), "out-of-range price rejected");
    FixedBitset bits(130);
    bits.set(63); bits.set(64); bits.set(129);
    check(bits.find_next_set(0) == 63 && bits.find_next_set(64) == 64 && bits.find_next_set(65) == 129, "forward word boundaries");
    check(bits.find_prev_set(129) == 129 && bits.find_prev_set(128) == 64, "reverse word boundaries");
    bits.clear(64);
    check(bits.find_next_set(64) == 129 && bits.find_prev_set(128) == 63, "clear updates scanning");
    SPSCRingBuffer<int, 4> queue;
    int value;
    check(!queue.pop(value), "empty queue");
    check(queue.push(1) && queue.push(2) && queue.push(3) && !queue.push(4), "queue capacity");
    check(queue.pop(value) && value == 1 && queue.push(4), "queue wrap");
    check(queue.pop(value) && value == 2 && queue.pop(value) && value == 3 && queue.pop(value) && value == 4, "queue FIFO");
    check(!queue.pop(value), "drained queue");
    std::cout << "Matching, cancellation, bitset and SPSC checks passed\n";
}
