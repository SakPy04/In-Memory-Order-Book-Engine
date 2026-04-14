#include "../include/OrderBook.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

static int tr = 0, tp = 0;

#define TEST(name) void test_##name()
#define RUN(name)  do { \
    ++tr; \
    try { test_##name(); ++tp; \
          std::cout << "  [PASS] " #name "\n"; } \
    catch(const std::exception& e) { \
          std::cout << "  [FAIL] " #name " => " << e.what() << "\n"; } \
} while(0)

#define ASSERT(cond) do { if(!(cond)) throw std::runtime_error(#cond " is false"); } while(0)

#define ASSERT_EQ(a,b) do { if((a)!=(b)) { \
    throw std::runtime_error(std::string(#a "=") + std::to_string(a) + " != " + std::to_string(b)); } } while(0)

#define ASSERT_NEAR(a,b,eps) do { if(std::abs((a)-(b))>(eps)) { \
    throw std::runtime_error(std::string(#a "=") + std::to_string(a) + " not near " + std::to_string(b)); } } while(0)

TEST(basic_bid_ask) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY,  100.0, 10);
    book.add_limit_order(2, Side::SELL, 101.0, 10);

    ASSERT_NEAR(book.best_bid(), 100.0, 1e-9);
    ASSERT_NEAR(book.best_ask(), 101.0, 1e-9);
    ASSERT_NEAR(book.spread(),     1.0, 1e-9);
    ASSERT_NEAR(book.mid_price(), 100.5, 1e-9);
}

TEST(no_match_different_price) {
    OrderBook book("TEST");
    auto t1 = book.add_limit_order(1, Side::BUY,  99.0, 5);
    auto t2 = book.add_limit_order(2, Side::SELL, 101.0, 5);
    ASSERT_EQ((int)t1.size(), 0);
    ASSERT_EQ((int)t2.size(), 0);
    ASSERT_EQ((int)book.num_bid_levels(), 1);
    ASSERT_EQ((int)book.num_ask_levels(), 1);
}

TEST(full_match) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY,  100.0, 10);
    auto trades = book.add_limit_order(2, Side::SELL, 100.0, 10);
    ASSERT_EQ((int)trades.size(), 1);
    ASSERT_EQ(trades[0].quantity, 10ULL);
    ASSERT_NEAR(trades[0].price, 100.0, 1e-9);


    ASSERT_EQ((int)book.num_bid_levels(), 0);
    ASSERT_EQ((int)book.num_ask_levels(), 0);
}

TEST(partial_match) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY, 100.0, 20);
    auto trades = book.add_limit_order(2, Side::SELL, 100.0, 10);
    ASSERT_EQ((int)trades.size(), 1);
    ASSERT_EQ(trades[0].quantity, 10ULL);
    ASSERT_EQ(book.total_bid_volume(), 10ULL);
    ASSERT_EQ((int)book.num_bid_levels(), 1);
}

TEST(aggressor_larger_than_resting) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::SELL, 100.0, 5);
    auto trades = book.add_limit_order(2, Side::BUY, 100.0, 15);
    ASSERT_EQ((int)trades.size(), 1);
    ASSERT_EQ(trades[0].quantity, 5ULL);
    ASSERT_EQ(book.total_bid_volume(), 10ULL);
    ASSERT_EQ((int)book.num_ask_levels(), 0);
}

TEST(multi_level_sweep) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::SELL, 100.0, 5);
    book.add_limit_order(2, Side::SELL, 101.0, 5);
    book.add_limit_order(3, Side::SELL, 102.0, 5);

    auto trades = book.add_limit_order(4, Side::BUY, 102.0, 15);
    ASSERT_EQ((int)trades.size(), 3);
    ASSERT_EQ((int)book.num_ask_levels(), 0);
}

TEST(cancel_order) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY, 100.0, 10);
    ASSERT_EQ((int)book.num_bid_levels(), 1);
    bool ok = book.cancel_order(1);
    ASSERT(ok);
    ASSERT_EQ((int)book.num_bid_levels(), 0);
}

TEST(cancel_nonexistent) {
    OrderBook book("TEST");
    bool ok = book.cancel_order(9999);
    ASSERT(!ok);
}

TEST(cancel_already_filled) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY,  100.0, 5);
    book.add_limit_order(2, Side::SELL, 100.0, 5);
    bool ok = book.cancel_order(1);
    ASSERT(!ok);
}

TEST(fifo_priority) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY, 100.0, 5);
    book.add_limit_order(2, Side::BUY, 100.0, 5);

    auto trades = book.add_limit_order(3, Side::SELL, 100.0, 5);
    ASSERT_EQ((int)trades.size(), 1);
    ASSERT_EQ(trades[0].buy_order_id, 1ULL);
    ASSERT_EQ(book.total_bid_volume(), 5ULL);
}

TEST(market_order) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::SELL, 100.0, 10);
    auto trades = book.add_market_order(2, Side::BUY, 7);
    ASSERT_EQ((int)trades.size(), 1);
    ASSERT_EQ(trades[0].quantity, 7ULL);
    ASSERT_EQ(book.total_ask_volume(), 3ULL);
}

TEST(market_order_no_liquidity) {
    OrderBook book("TEST");
    auto trades = book.add_market_order(1, Side::BUY, 100);
    ASSERT_EQ((int)trades.size(), 0);
    Order* o = book.get_order(1);
    ASSERT(o != nullptr);
    ASSERT(o->status == OrderStatus::CANCELLED);
}

TEST(duplicate_order_id_throws) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY, 100.0, 5);
    bool threw = false;
    try { book.add_limit_order(1, Side::BUY, 100.0, 5); }
    catch(const std::invalid_argument&) { threw = true; }
    ASSERT(threw);
}

TEST(volume_tracking) {
    OrderBook book("TEST");
    book.add_limit_order(1, Side::BUY, 100.0, 10);
    book.add_limit_order(2, Side::BUY, 99.0,  20);
    book.add_limit_order(3, Side::SELL, 101.0, 15);
    ASSERT_EQ(book.total_bid_volume(), 30ULL);
    ASSERT_EQ(book.total_ask_volume(), 15ULL);
    book.cancel_order(2);
    ASSERT_EQ(book.total_bid_volume(), 10ULL);
}

int main() {
    std::cout << "Running OrderBook unit tests...\n\n";

    RUN(basic_bid_ask);
    RUN(no_match_different_price);
    RUN(full_match);
    RUN(partial_match);
    RUN(aggressor_larger_than_resting);
    RUN(multi_level_sweep);
    RUN(cancel_order);
    RUN(cancel_nonexistent);
    RUN(cancel_already_filled);
    RUN(fifo_priority);
    RUN(market_order);
    RUN(market_order_no_liquidity);
    RUN(duplicate_order_id_throws);
    RUN(volume_tracking);

    std::cout << "\n" << tp << "/" << tr << " tests passed.\n";
    return tp == tr ? 0 : 1;
}
