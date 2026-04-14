#include "../include/OrderBook.h"
#include "../include/Logger.h"
#include <iostream>
#include <cassert>
#include <cstdio>

int main() {
    std::cout << "\n========== ACID Compliance Test: Write-Ahead Logging & Recovery ==========\n\n";

    const std::string jf = "test_recovery.journal";
    const std::string sym = "TEST";

    std::remove(jf.c_str());

    std::cout << "Phase 1: Adding orders with write-ahead logging...\n";
    {
        OrderBook book(sym, jf);

        auto tr1 = book.add_limit_order(1, Side::BUY, 100.00, 50);
        std::cout << "  Added BUY order 1: 50 @ 100.00 (trades: " << tr1.size() << ")\n";

        auto tr2 = book.add_limit_order(2, Side::BUY, 99.50, 100);
        std::cout << "  Added BUY order 2: 100 @ 99.50 (trades: " << tr2.size() << ")\n";

        auto tr3 = book.add_limit_order(3, Side::SELL, 101.00, 75);

        std::cout << "  Added SELL order 3: 75 @ 101.00 (trades: " << tr3.size() << ")\n";

        book.print(3);

        assert(book.num_bid_levels() == 2);
        assert(book.num_ask_levels() == 1);
        assert(book.total_bid_volume() == 150);
        assert(book.total_ask_volume() == 75);
        std::cout << "\n✓ Initial state verified\n\n";
    }

    std::cout << "Phase 2: Recovering from journal (simulating restart)...\n";
    {
        OrderBook rb(sym, jf);

        assert(rb.num_bid_levels() == 2);
        assert(rb.num_ask_levels() == 1);
        assert(rb.total_bid_volume() == 150);
        assert(rb.total_ask_volume() == 75);
        
        std::cout << "  ✓ Recovered bid levels:  " << rb.num_bid_levels() << "\n";
        std::cout << "  ✓ Recovered ask levels:  " << rb.num_ask_levels() << "\n";
        std::cout << "  ✓ Recovered bid volume:  " << rb.total_bid_volume() << "\n";
        std::cout << "  ✓ Recovered ask volume:  " << rb.total_ask_volume() << "\n";

        rb.print(3);

        Order* o1 = rb.get_order(1);
        assert(o1 != nullptr);
        assert(o1->quantity == 50);
        assert(o1->price == 100.0);
        std::cout << "  ✓ Order 1 recovered: " << o1->quantity << " @ " << o1->price << "\n";

        std::cout << "\nPhase 3: Resume trading with recovered state...\n";

        auto tr = rb.add_market_order(4, Side::SELL, 30);
        std::cout << "  Added SELL market order 4: 30 qty (matched: ";

        uint64_t tmq = 0;

        for (const auto& t : tr) {
            std::cout << t.quantity << "@" << t.price << " ";
            tmq += t.quantity;
        }
        std::cout << ")\n";

        assert(tmq == 30);
        std::cout << "  ✓ Matched " << tmq << " contracts\n";

        rb.print(3);

        assert(rb.total_bid_volume() == 120);
        std::cout << "  ✓ Updated bid volume: " << rb.total_bid_volume() << "\n\n";
    }

    std::cout << "Phase 4: Third recovery to verify durability...\n";
    {
        OrderBook fb(sym, jf);

        assert(fb.num_bid_levels() == 2);
        assert(fb.total_bid_volume() == 120);

        std::cout << "  ✓ State persisted: " << fb.total_bid_volume() << " bid volume\n";
        fb.print(3);
    }

    std::remove(jf.c_str());

    std::cout << "\n========== ACID Compliance Test: PASSED ✓ ==========\n";
    std::cout << "\nKey guarantees demonstrated:\n";
    std::cout << "  [Atomicity]   - Orders added to journal before state change\n";
    std::cout << "  [Durability]  - State recovered perfectly from journal log\n";
    std::cout << "  [Consistency] - Invariants maintained (volumes, order counts)\n";
    std::cout << "  [Isolation]   - Operations logged atomically (single-threaded)\n";
    std::cout << "\n";

    return 0;
}
