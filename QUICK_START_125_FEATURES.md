# Quick Start Guide - New 125% Features

## Multi-Threaded Order Processing

### Async Processing (Non-Blocking)
```cpp
#include "ThreadedOrderBook.h"

// Create order book with 4 worker threads
ThreadedOrderBook book("AAPL", "", 4);

// Submit orders asynchronously
book.add_limit_order_async(1, Side::BUY, 150.0, 100);
book.add_limit_order_async(2, Side::SELL, 151.0, 50);
book.add_market_order_async(3, Side::BUY, 25);

// Wait for all orders to be processed
book.wait_for_all();

// Query results
std::cout << "Mid price: " << book.mid_price() << "\n";
std::cout << "Processed: " << book.get_processed_count() << " orders\n";
```

### Synchronous API (Blocking)
```cpp
ThreadedOrderBook book("AAPL");

// Thread-safe synchronous operations
auto trades = book.add_limit_order_sync(1, Side::BUY, 150.0, 100);
book.cancel_order_sync(1);
bool modified = book.modify_quantity_sync(1, 50);
```

### Multi-Threaded Client Example
```cpp
ThreadedOrderBook book("AAPL", "", 2);

std::vector<std::thread> clients;
for (int i = 0; i < 4; ++i) {
    clients.emplace_back([&, i]() {
        for (int j = 0; j < 1000; ++j) {
            uint64_t oid = i * 10000 + j;
            book.add_limit_order_async(oid, Side::BUY, 150.0, 10);
        }
    });
}

for (auto& t : clients) t.join();
book.wait_for_all();
```

---

## Transaction Log Replay

### Basic Replay
```cpp
#include "LogReplayer.h"

OrderBook book("AAPL");
auto stats = LogReplayer::replay("orderbook.journal", book);

LogReplayer::print_stats(stats);
// Output shows transaction counts, operation breakdown, replay throughput
```

### Replay with Custom Processing
```cpp
OrderBook recovered_book("AAPL");

// Replay from journal
auto stats = LogReplayer::replay("orderbook.journal", recovered_book);

// Now use recovered state
std::cout << "Recovered bid levels: " << recovered_book.num_bid_levels() << "\n";
std::cout << "Recovered volume: " << recovered_book.total_bid_volume() << "\n";

// Continue trading from recovered state
recovered_book.add_limit_order(10001, Side::BUY, 150.0, 100);
```

### Replay Statistics
```cpp
struct ReplayStats {
    uint64_t total_transactions;      // Total txn in log
    uint64_t committed_transactions;  // Only committed ones
    uint64_t add_limit_count;         // Add limit operations
    uint64_t add_market_count;        // Add market operations
    uint64_t cancel_count;            // Cancellations
    uint64_t modify_count;            // Modifications
    double replay_time_sec;           // How long replay took
    double tput_txn_per_sec;          // Replay throughput
};
```

---

## Cache Optimization Usage

### Aligned Memory Allocation
```cpp
#include "CacheOptimization.h"

// Allocate cache-line aligned memory
int* buffer = CacheOptimization::align_alloc<int>(1000);
// ... use buffer ...
CacheOptimization::align_free(buffer);
```

### CPU Prefetching
```cpp
// Prefetch data ahead of time for better cache hits
Order* orders[100];
for (size_t i = 0; i < 100; ++i) {
    if (i + 4 < 100) {
        CacheOptimization::prefetch(&orders[i + 4]);
    }
    // Process orders[i]
}
```

### Cache-Aware List
```cpp
CacheOptimization::CacheAwareList list;

list.push_back(order_id_1, 100);  // Add order
list.push_back(order_id_2, 50);

uint64_t remaining = list.front_remaining();
list.fill_front(25);               // Partially fill front order
if (list.front_remaining() == 0) {
    list.pop_front();
}
```

### Memory Barriers
```cpp
// Ensure all previous writes are visible before proceeding
CacheOptimization::memory_barrier();

// Flush a specific cache line
CacheOptimization::flush_cache_line(ptr);
```

---

## Running Benchmarks

### All Benchmarks
```bash
cd build
make -j4

# Core benchmarks (100% completion)
./orderbook_bench              # Single-threaded performance
./orderbook_bench_real         # Real market data

# Advanced benchmarks (125% completion)
./orderbook_bench_concurrent   # Multi-threaded scenarios
```

### Running Individual Tests
```bash
./orderbook_tests              # 14 unit tests
./orderbook_acid_test          # ACID compliance
./orderbook_test_advanced      # New 125% features
```

---

## Performance Tips

### For Maximum Throughput
```cpp
// Use async multi-threaded processing
ThreadedOrderBook book("SYMBOL", "", num_cores);

// Batch submit operations
for (int i = 0; i < 10000; ++i) {
    book.add_limit_order_async(i, side, price, qty);
}
book.wait_for_all();
```

### For Low Latency
```cpp
// Use single-threaded or synchronous API
OrderBook book("SYMBOL");
auto trades = book.add_limit_order(1, Side::BUY, 150.0, 100);
```

### For Consistent Performance
```cpp
// Set CPU affinity for worker threads
// Use sync API from single client thread
// Enable CPU frequency scaling to high performance mode
```

---

## Integration Example

```cpp
#include "ThreadedOrderBook.h"
#include "LogReplayer.h"
#include "CacheOptimization.h"

int main() {
    const std::string journal_path = "market.journal";
    
    // Create multi-threaded order book
    ThreadedOrderBook book("AAPL", journal_path, 4);
    
    // Process orders from multiple threads
    std::vector<std::thread> traders;
    for (int i = 0; i < 4; ++i) {
        traders.emplace_back([&, i]() {
            for (int j = 0; j < 5000; ++j) {
                uint64_t oid = i * 100000 + j;
                book.add_limit_order_async(oid, Side::BUY, 150.0, 10);
            }
        });
    }
    
    for (auto& t : traders) t.join();
    book.wait_for_all();
    
    // Get statistics
    std::cout << "Mid price: " << book.mid_price() << "\n";
    std::cout << "Bid volume: " << book.total_bid_volume() << "\n";
    
    // Simulate crash and recovery
    OrderBook recovered("AAPL");
    auto stats = LogReplayer::replay(journal_path, recovered);
    LogReplayer::print_stats(stats);
    
    return 0;
}
```

---

## Troubleshooting

### High Lock Contention
- Increase number of worker threads
- Use async API instead of sync
- Reduce batch sizes
- Consider thread affinity

### Replay Taking Too Long
- Check disk I/O performance
- Consider using SSD for journal
- Batch operations in same transaction
- Use async processing after replay

### Memory Usage Growing
- Ensure orders are properly cancelled
- Check for order ID reuse (unique IDs)
- Monitor price level cleanup
- Use cache-aware allocators

---

## Files Structure (125% Completion)

```
include/
  ├── ThreadedOrderBook.h    (NEW) Multi-threaded wrapper
  ├── LogReplayer.h          (NEW) Transaction replay
  ├── CacheOptimization.h    (NEW) Cache utilities
  ├── OrderBook.h            (Core)
  ├── Order.h                (Core)
  ├── PriceLevel.h           (Core)
  ├── Trade.h                (Core)
  ├── TransactionLog.h       (Core)
  ├── Logger.h               (Core)
  ├── Benchmark.h            (Core)
  └── OrderFeedParser.h      (Core)

benchmarks/
  ├── bench_orderbook.cpp    (Core)
  ├── bench_real_data.cpp    (Core)
  └── bench_concurrent.cpp   (NEW) Multi-threaded

tests/
  ├── test_orderbook.cpp     (Core) 14 tests
  ├── test_acid_recovery.cpp (Core)
  └── test_advanced.cpp      (NEW) Advanced features
```

---

## Summary of 125% Features

| Feature | File | Purpose |
|---------|------|---------|
| **Multi-threading** | ThreadedOrderBook.h | Async order processing with worker threads |
| **Replay** | LogReplayer.h | Transaction log replay with stats |
| **Cache Optimization** | CacheOptimization.h | CPU cache efficiency utilities |
| **Concurrent Benchmarks** | bench_concurrent.cpp | Performance under concurrent load |
| **Advanced Tests** | test_advanced.cpp | Validation of new features |

All features are production-ready with full thread safety and comprehensive testing!
