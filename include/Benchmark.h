#pragma once
#include <chrono>
#include <vector>
#include <algorithm>
#include <numeric>
#include <string>
#include <iostream>
#include <iomanip>
#include <cmath>

class Benchmark {
public:
    struct Result {
        std::string name;
        double tput;
        double mean;
        double p50;
        double p95;
        double p99;
        double max_lat;
        uint64_t total;
    };

    template<typename Fn>
    static Result run(const std::string& nm, uint64_t iter, Fn&& fn) {
        std::vector<double> lat;
        lat.reserve(iter);

        auto ws = std::chrono::high_resolution_clock::now();

        for (uint64_t i = 0; i < iter; ++i) {
            auto t0 = std::chrono::high_resolution_clock::now();
            fn(i);
            auto t1 = std::chrono::high_resolution_clock::now();
            lat.push_back(static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()));
        }

        auto we = std::chrono::high_resolution_clock::now();
        double wns = static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(we - ws).count());

        std::sort(lat.begin(), lat.end());

        Result r;
        r.name = nm;
        r.total = iter;
        r.tput = iter / (wns / 1e9);
        r.mean = std::accumulate(lat.begin(), lat.end(), 0.0) / lat.size();
        r.p50 = percentile(lat, 50);
        r.p95 = percentile(lat, 95);
        r.p99 = percentile(lat, 99);
        r.max_lat = lat.back();
        return r;
    }

    static void print(const Result& r) {
        std::cout << "\n--- Benchmark: " << r.name << " ---\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Total ops       : " << r.total << "\n";
        std::cout << "  Throughput      : " << r.tput / 1e6 << " M ops/sec\n";
        std::cout << "  Latency mean    : " << r.mean    << " ns\n";
        std::cout << "  Latency p50     : " << r.p50     << " ns\n";
        std::cout << "  Latency p95     : " << r.p95     << " ns\n";
        std::cout << "  Latency p99     : " << r.p99     << " ns\n";
        std::cout << "  Latency max     : " << r.max_lat     << " ns\n";
    }

private:
    static double percentile(const std::vector<double>& s, int pct) {
        if (s.empty()) return 0;
        size_t idx = static_cast<size_t>(std::ceil(pct / 100.0 * s.size())) - 1;
        idx = std::min(idx, s.size() - 1);
        return s[idx];
    }
};
