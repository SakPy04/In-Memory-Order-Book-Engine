#include "../include/ThreadedOrderBook.h"
#include "../include/LogReplayer.h"
#include <iostream>
#include <cassert>

void test_threaded_order_book() {
    std::cout << "\n=== Testing ThreadedOrderBook ===\n";
    
    ThreadedOrderBook book("TEST", "", 2);
    
    book.add_limit_order_async(1, Side::BUY, 100.0, 10);
    book.add_limit_order_async(2, Side::BUY, 99.5, 20);
    book.add_limit_order_async(3, Side::SELL, 101.0, 15);
    
    book.wait_for_all();
    
    std::cout << "  Added orders asynchronously\n";
    std::cout << "  Bid levels: " << book.num_bid_levels() << "\n";
    std::cout << "  Ask levels: " << book.num_ask_levels() << "\n";
    
    assert(book.num_bid_levels() > 0);
    assert(book.num_ask_levels() > 0);
    
    std::cout << "  ✓ ThreadedOrderBook tests passed\n\n";
}

void test_log_replay() {
    std::cout << "\n=== Testing LogReplayer ===\n";
    
    const std::string jf = "test_replay.journal";
    std::remove(jf.c_str());
    
    {
        OrderBook book1("TEST", jf);
        book1.add_limit_order(1, Side::BUY, 100.0, 50);
        book1.add_limit_order(2, Side::SELL, 101.0, 30);
        book1.cancel_order(1);
        
        std::cout << "  Created journal with 3 operations\n";
    }
    
    OrderBook book2("TEST");
    auto stats = LogReplayer::replay(jf, book2);
    
    std::cout << "  Replayed " << stats.committed_transactions << " transactions\n";
    std::cout << "  Add Limit: " << stats.add_limit_count 
              << ", Cancels: " << stats.cancel_count << "\n";
    
    assert(stats.committed_transactions > 0);
    assert(stats.add_limit_count > 0);
    
    LogReplayer::print_stats(stats);
    
    std::cout << "  ✓ LogReplayer tests passed\n\n";
}

void test_sync_concurrent_access() {
    std::cout << "\n=== Testing Synchronized Concurrent Access ===\n";
    
    ThreadedOrderBook book("TEST");
    
    auto t1 = std::thread([&]() {
        for (int i = 0; i < 100; ++i) {
            book.add_limit_order_sync(i + 1, Side::BUY, 100.0 - i * 0.1, 10);
        }
    });
    
    auto t2 = std::thread([&]() {
        for (int i = 0; i < 100; ++i) {
            book.add_limit_order_sync(1000 + i, Side::SELL, 105.0 + i * 0.1, 15);
        }
    });
    
    t1.join();
    t2.join();
    
    std::cout << "  Both threads completed\n";
    std::cout << "  Bid levels: " << book.num_bid_levels() << "\n";
    std::cout << "  Ask levels: " << book.num_ask_levels() << "\n";
    std::cout << "  Total bid volume: " << book.total_bid_volume() << "\n";
    std::cout << "  Total ask volume: " << book.total_ask_volume() << "\n";
    
    assert(book.num_bid_levels() > 0 || book.num_ask_levels() > 0);
    assert(book.total_bid_volume() > 0 || book.total_ask_volume() > 0);
    
    std::cout << "  ✓ Concurrent access tests passed\n\n";
}

int main() {
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << "ADVANCED FEATURE TESTS (100% & 125% COMPLETION)\n";
    std::cout << std::string(70, '=') << "\n";
    
    try {
        test_threaded_order_book();
        test_log_replay();
        test_sync_concurrent_access();
        
        std::cout << std::string(70, '=') << "\n";
        std::cout << "ALL TESTS PASSED ✓\n";
        std::cout << std::string(70, '=') << "\n\n";
    } catch (const std::exception& e) {
        std::cerr << "TEST FAILED: " << e.what() << "\n";
        return 1;
    }
    
    return 0;
}
