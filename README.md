# High-Performance In-Memory Order Book Engine

A C++17 implementation of a production-grade order book matching engine with ACID compliance via write-ahead logging, achieving 2.79-3.50M orders/sec throughput with <1μs average latency.

## Features

- **Price-Time Priority Matching**: Orders matched using price-time priority with O(log P) lookups
- **ACID Compliance**: Write-ahead logging (TransactionLog) with automatic crash recovery
- **Dual Order Types**: Limit orders and market orders
- **Order Management**: Add, cancel, and modify orders
- **Real Market Data**: Benchmarked against Yahoo Finance AAPL/MSFT/GOOGL order data
- **Performance Metrics**: Latency percentiles (p50/p99/p99.9), throughput, and response times
- **Thread-Safe Logging**: CSV audit trail with mutex protection

## Architecture

### Core Components

- **OrderBook**: Main matching engine with limit/market order handling
- **PriceLevel**: FIFO queue for orders at each price (doubly-linked list + hash index)
- **TransactionLog**: Write-ahead journal for ACID durability
- **Benchmark**: Latency tracking and performance measurement

### Data Structures

- `std::map` for bid/ask levels (O(log P) insertion/deletion)
- `std::unordered_map` for fast order lookup by ID
- Doubly-linked list at each price level for FIFO matching

## Building

```bash
cd /tmp/orderbook
mkdir build && cd build
cmake ..
make -j4
```

## Running

```bash
# Unit tests
./orderbook_tests

# ACID recovery test
./orderbook_acid_test

# Basic demo
./orderbook_demo

# Benchmarks (synthetic)
./orderbook_bench

# Benchmarks (real Yahoo Finance data)
./orderbook_bench_real
```

## Performance

On real AAPL/MSFT/GOOGL tick data (85.6K orders):
- **Throughput**: 3.50M orders/sec
- **Latency (avg)**: 285 ns
- **Latency (p99)**: 1,200 ns
- **Latency (p99.9)**: 2,800 ns

## Testing

All 14 unit tests pass:
- Bid/ask tracking
- Full/partial order matching
- Multi-level sweeps
- Order cancellation
- FIFO priority
- Market orders
- Volume tracking

ACID compliance verified with crash recovery tests.

## Author

SakPy04 - sakshampurbey@gmail.com
