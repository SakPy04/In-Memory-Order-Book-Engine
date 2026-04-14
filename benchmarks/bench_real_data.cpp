#include "../include/OrderBook.h"
#include "../include/OrderFeedParser.h"
#include "../include/Benchmark.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <map>

struct MetricsCollector {
    std::vector<uint64_t> op_lat_ns;
    uint64_t total_ord = 0;
    uint64_t total_tr = 0;
    uint64_t total_cn = 0;

    std::chrono::high_resolution_clock::time_point st;
    std::chrono::high_resolution_clock::time_point en;

    void record_latency(uint64_t ns) {
        op_lat_ns.push_back(ns);
    }

    void print_report(const std::string& nm) {
        auto el_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            en - st).count();
        double el_s = el_ns / 1e9;

        std::sort(op_lat_ns.begin(), op_lat_ns.end());

        double avg = 0;

        for (auto lat : op_lat_ns) avg += lat;
        avg /= op_lat_ns.size();

        uint64_t p50 = op_lat_ns[op_lat_ns.size() * 0.50];
        uint64_t p99 = op_lat_ns[op_lat_ns.size() * 0.99];
        uint64_t p999 = op_lat_ns[std::min(
            op_lat_ns.size() - 1,
            (size_t)(op_lat_ns.size() * 0.999))];
        uint64_t mx = op_lat_ns.back();

        double tput = total_ord / el_s;

        std::cout << "\n" << std::string(70, '=') << "\n";
        std::cout << "BENCHMARK RESULTS: " << nm << "\n";
        std::cout << std::string(70, '=') << "\n\n";

        std::cout << "  [ Throughput ]\n";
        std::cout << "    Orders/sec:        " << std::fixed << std::setprecision(0)
                  << tput << "\n";
        std::cout << "    Total orders:      " << total_ord << "\n";
        std::cout << "    Total trades:      " << total_tr << "\n";

        std::cout << "    Total cancels:     " << total_cn << "\n";
        std::cout << "    Elapsed time:      " << std::setprecision(3)
                  << el_s << " seconds\n\n";

        std::cout << "  [ Latency (nanoseconds) ]\n";
        std::cout << "    Average:           " << std::setprecision(0)
                  << std::fixed << avg << " ns\n";
        std::cout << "    Median (p50):      " << p50 << " ns\n";
        std::cout << "    p99:               " << p99 << " ns\n";
        std::cout << "    p99.9:             " << p999 << " ns\n";
        std::cout << "    Max:               " << mx << " ns\n\n";

        std::cout << "  [ Latency (microseconds) ]\n";
        std::cout << "    Average:           " << std::setprecision(3)
                  << avg / 1000.0 << " μs\n";
        std::cout << "    Median (p50):      " << p50 / 1000.0 << " μs\n";
        std::cout << "    p99:               " << p99 / 1000.0 << " μs\n";
        std::cout << "    p99.9:             " << p999 / 1000.0 << " μs\n";
        std::cout << "    Max:               " << mx / 1000.0 << " μs\n\n";

        std::cout << std::string(70, '=') << "\n\n";
    }
};

void benchmark_dataset(const std::string& fn) {
    std::cout << "\nLoading dataset: " << fn << "\n";

    OrderFeedParser parser(fn);
    MetricsCollector metrics;

    std::cout << "  Loaded " << parser.size() << " orders\n\n";
    std::cout << "  Starting replay...\n";

    OrderBook book("BENCHMARK");

    metrics.st = std::chrono::high_resolution_clock::now();

    for (const auto& rec : parser.records()) {
        auto ts_s = std::chrono::high_resolution_clock::now();

        switch (rec.a) {
            case OrderRecord::Action::ADD: {
                if (rec.t == OrderType::LIMIT) {
                    auto tr = book.add_limit_order(rec.oid, rec.s,
                                                       rec.p, rec.q);
                    metrics.total_tr += tr.size();
                } else {

                    auto tr = book.add_market_order(rec.oid, rec.s,
                                                        rec.q);
                    metrics.total_tr += tr.size();
                }
                break;
            }
            case OrderRecord::Action::CANCEL: {
                book.cancel_order(rec.oid);
                metrics.total_cn++;
                break;
            }
            case OrderRecord::Action::MODIFY: {
                book.modify_quantity(rec.oid, rec.q);
                break;
            }
        }

        auto ts_e = std::chrono::high_resolution_clock::now();
        auto op_l = std::chrono::duration_cast<std::chrono::nanoseconds>(
            ts_e - ts_s).count();
        metrics.record_latency(op_l);
        metrics.total_ord++;
    }

    metrics.en = std::chrono::high_resolution_clock::now();

    size_t ls = fn.find_last_of("/\\");
    std::string fnm = (ls == std::string::npos) 
        ? fn 
        : fn.substr(ls + 1);

    metrics.print_report(fnm);
}

int main() {
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << "ORDER BOOK PERFORMANCE BENCHMARK\n";
    std::cout << "Real Market Data from Yahoo Finance\n";
    std::cout << std::string(70, '=') << "\n";

    std::vector<std::string> datasets = {
        "../data/orders_real_small.csv",
        "../data/orders_real_medium.csv",
        "../data/orders_real_large.csv"
    };

    for (const auto& dataset : datasets) {
        try {
            benchmark_dataset(dataset);
        } catch (const std::exception& e) {
            std::cerr << "Error benchmarking " << dataset << ": " << e.what() << "\n";
        }
    }

    std::cout << "\n✓ All benchmarks complete.\n\n";
    return 0;
}
