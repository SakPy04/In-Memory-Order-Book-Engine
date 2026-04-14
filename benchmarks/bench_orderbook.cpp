#include "../include/OrderBook.h"
#include "../include/Benchmark.h"
#include <random>
#include <iostream>

int main() {
    std::cout << "=== Order Book Benchmarks ===\n";

    constexpr int N = 200'000;
    std::mt19937 rng(42);

    {
        OrderBook book("BENCH");
        std::uniform_real_distribution<double> bid_dist(90.0, 99.0);
        std::uniform_real_distribution<double> ask_dist(101.0, 110.0);
        std::uniform_int_distribution<uint64_t> qty_dist(1, 100);


        auto result = Benchmark::run("Limit Order Insertion (no match)", N, [&](uint64_t i) {
            uint64_t id    = i + 1;
            double   px = (i % 2 == 0) ? bid_dist(rng) : ask_dist(rng);
            Side     side  = (i % 2 == 0) ? Side::BUY : Side::SELL;
            book.add_limit_order(id, side, px, qty_dist(rng));
        });
        Benchmark::print(result);
    }

    {
        OrderBook book("BENCH");
        for (uint64_t i = 1; i <= N; ++i) {
            double px = (i % 2 == 0) ? 99.0 : 101.0;
            Side   side  = (i % 2 == 0) ? Side::BUY : Side::SELL;

            book.add_limit_order(i, side, px, 10);
        }

        auto result = Benchmark::run("Cancel Order", N, [&](uint64_t i) {
            book.cancel_order(i + 1);
        });
        Benchmark::print(result);
    }

    {
        OrderBook book("BENCH");
        uint64_t next_id = 1;

        for (int i = 0; i < 1000; ++i) {
            book.add_limit_order(next_id++, Side::SELL, 100.0 + (i % 10) * 0.01, 1000);
        }

        auto result = Benchmark::run("Order Matching (crossing)", N, [&](uint64_t) {
            book.add_limit_order(next_id++, Side::SELL, 100.0, 10);
            book.add_limit_order(next_id++, Side::BUY,  100.0, 10);

        });
        Benchmark::print(result);
    }

    {
        OrderBook book("BENCH");
        uint64_t next_id = 1;

        auto result = Benchmark::run("Market Order", N, [&](uint64_t i) {
            if (i % 100 == 0) {
                for (int j = 0; j < 100; ++j)
                    book.add_limit_order(next_id++, Side::SELL, 100.0, 100);
            }

            book.add_market_order(next_id++, Side::BUY, 1);
        });
        Benchmark::print(result);
    }

    {
        OrderBook book("BENCH");
        for (uint64_t i = 1; i <= 10000; ++i) {
            double px = (i % 2 == 0) ? (90.0 + i * 0.001) : (110.0 - i * 0.001);
            book.add_limit_order(i, (i % 2 == 0) ? Side::BUY : Side::SELL, px, 10);
        }

        auto result = Benchmark::run("Best Bid/Ask Query", 1'000'000, [&](uint64_t) {
            volatile double b = book.best_bid();
            volatile double a = book.best_ask();
            (void)b; (void)a;
        });
        Benchmark::print(result);
    }

    std::cout << "\nBenchmarks complete.\n";
    return 0;
}
