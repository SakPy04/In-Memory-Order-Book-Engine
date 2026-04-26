#include "../include/ThreadedOrderBook.h"
#include "../include/Benchmark.h"
#include <iostream>
#include <random>
#include <chrono>
#include <iomanip>

void bench_single_threaded_high_volume() {
    std::cout << "\n=== Single-Threaded High Volume Benchmark ===\n";
    
    OrderBook book("BENCH");
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> bid_dist(90.0, 99.0);
    std::uniform_real_distribution<double> ask_dist(101.0, 110.0);
    std::uniform_int_distribution<uint64_t> qty_dist(1, 100);
    
    constexpr int N = 100'000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 1; i <= N; ++i) {
        double px = (i % 2 == 0) ? bid_dist(rng) : ask_dist(rng);
        Side s = (i % 2 == 0) ? Side::BUY : Side::SELL;
        book.add_limit_order(i, s, px, qty_dist(rng));
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    
    double tput = N / (ns / 1e9);
    std::cout << "  Orders processed:  " << N << "\n";
    std::cout << "  Time:              " << std::fixed << std::setprecision(3)
              << (ns / 1e9) << " seconds\n";
    std::cout << "  Throughput:        " << std::fixed << std::setprecision(0)
              << tput << " orders/sec\n\n";
}

void bench_multi_threaded(int num_threads, int orders_per_thread) {
    std::cout << "\n=== Multi-Threaded Benchmark (" << num_threads << " threads) ===\n";
    
    ThreadedOrderBook book("BENCH", "", num_threads);
    std::vector<std::mt19937> rngs;
    
    for (int i = 0; i < num_threads; ++i) {
        rngs.emplace_back(42 + i);
    }
    
    auto start = std::chrono::high_resolution_clock::now();
    
    auto worker_fn = [&](int thread_id) {
        std::uniform_real_distribution<double> bid_dist(90.0, 99.0);
        std::uniform_real_distribution<double> ask_dist(101.0, 110.0);
        std::uniform_int_distribution<uint64_t> qty_dist(1, 100);
        
        uint64_t base_id = thread_id * 1000000ULL;
        
        for (int i = 0; i < orders_per_thread; ++i) {
            uint64_t oid = base_id + i;
            double px = (i % 2 == 0) ? bid_dist(rngs[thread_id]) : ask_dist(rngs[thread_id]);
            Side s = (i % 2 == 0) ? Side::BUY : Side::SELL;
            
            if (i % 3 == 0) {
                book.add_limit_order_async(oid, s, px, qty_dist(rngs[thread_id]));
            } else if (i % 3 == 1 && oid > base_id) {
                book.cancel_order_async(oid - 1);
            } else {
                book.add_market_order_async(oid, s, qty_dist(rngs[thread_id]));
            }
        }
    };
    
    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker_fn, i);
    }
    
    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }
    
    book.wait_for_all();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    
    int total = num_threads * orders_per_thread;
    double tput = total / (ns / 1e9);
    
    std::cout << "  Total orders:      " << total << "\n";
    std::cout << "  Time:              " << std::fixed << std::setprecision(3)
              << (ns / 1e9) << " seconds\n";
    std::cout << "  Throughput:        " << std::fixed << std::setprecision(0)
              << tput << " orders/sec\n";
    std::cout << "  Processed count:   " << book.get_processed_count() << "\n\n";
}

void bench_synchronous_multithread() {
    std::cout << "\n=== Synchronous API with Multiple Threads ===\n";
    
    ThreadedOrderBook book("BENCH");
    constexpr int num_threads = 4;
    constexpr int orders_per_thread = 25000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    auto worker_fn = [&](int thread_id) {
        std::uniform_real_distribution<double> bid_dist(90.0, 99.0);
        std::uniform_real_distribution<double> ask_dist(101.0, 110.0);
        std::uniform_int_distribution<uint64_t> qty_dist(1, 100);
        std::mt19937 rng(42 + thread_id);
        
        uint64_t base_id = thread_id * 1000000ULL;
        
        for (int i = 0; i < orders_per_thread; ++i) {
            uint64_t oid = base_id + i;
            double px = (i % 2 == 0) ? bid_dist(rng) : ask_dist(rng);
            Side s = (i % 2 == 0) ? Side::BUY : Side::SELL;
            
            book.add_limit_order_sync(oid, s, px, qty_dist(rng));
        }
    };
    
    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker_fn, i);
    }
    
    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    
    int total = num_threads * orders_per_thread;
    double tput = total / (ns / 1e9);
    
    std::cout << "  Total orders:      " << total << "\n";
    std::cout << "  Threads:           " << num_threads << "\n";
    std::cout << "  Time:              " << std::fixed << std::setprecision(3)
              << (ns / 1e9) << " seconds\n";
    std::cout << "  Throughput:        " << std::fixed << std::setprecision(0)
              << tput << " orders/sec\n\n";
}

int main() {
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << "CONCURRENT ORDER PROCESSING BENCHMARKS\n";
    std::cout << std::string(70, '=') << "\n";
    
    bench_single_threaded_high_volume();
    bench_multi_threaded(1, 100000);
    bench_multi_threaded(2, 50000);
    bench_multi_threaded(4, 25000);
    bench_synchronous_multithread();
    
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << "BENCHMARKS COMPLETED\n";
    std::cout << std::string(70, '=') << "\n\n";
    
    return 0;
}
