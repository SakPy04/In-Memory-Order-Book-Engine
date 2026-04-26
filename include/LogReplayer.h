#pragma once
#include "OrderBook.h"
#include "TransactionLog.h"
#include <chrono>
#include <iostream>
#include <iomanip>

struct ReplayStats {
    uint64_t total_transactions = 0;
    uint64_t committed_transactions = 0;
    uint64_t add_limit_count = 0;
    uint64_t add_market_count = 0;
    uint64_t cancel_count = 0;
    uint64_t modify_count = 0;
    double replay_time_sec = 0.0;
    double tput_txn_per_sec = 0.0;
};

class LogReplayer {
public:
    static ReplayStats replay(const std::string& journal_path, OrderBook& target_book) {
        ReplayStats stats;
        TransactionLog journal(journal_path);

        auto start_time = std::chrono::high_resolution_clock::now();

        auto txns = journal.recover();
        stats.total_transactions = txns.size();

        for (const auto& txn : txns) {
            if (!txn.committed) continue;
            
            stats.committed_transactions++;

            if (txn.data.empty()) continue;

            std::istringstream iss(txn.data);
            std::string ot_str;
            std::getline(iss, ot_str, '|');
            
            int ot_int = std::stoi(ot_str);
            auto ot = static_cast<TransactionLog::OperationType>(ot_int);

            try {
                switch (ot) {
                    case TransactionLog::OperationType::ADD_LIMIT_ORDER: {
                        uint64_t oid;
                        int si;
                        double p;
                        uint64_t q;
                        char d;
                        iss >> oid >> d >> si >> d >> p >> d >> q;
                        target_book.add_limit_order(oid, static_cast<Side>(si), p, q);
                        stats.add_limit_count++;
                        break;
                    }
                    case TransactionLog::OperationType::ADD_MARKET_ORDER: {
                        uint64_t oid;
                        int si;
                        uint64_t q;
                        char d;
                        iss >> oid >> d >> si >> d >> q;
                        target_book.add_market_order(oid, static_cast<Side>(si), q);
                        stats.add_market_count++;
                        break;
                    }
                    case TransactionLog::OperationType::CANCEL_ORDER: {
                        uint64_t oid;
                        iss >> oid;
                        target_book.cancel_order(oid);
                        stats.cancel_count++;
                        break;
                    }
                    case TransactionLog::OperationType::MODIFY_QUANTITY: {
                        uint64_t oid;
                        uint64_t nq;
                        char d;
                        iss >> oid >> d >> nq;
                        target_book.modify_quantity(oid, nq);
                        stats.modify_count++;
                        break;
                    }
                    default:
                        break;
                }
            } catch (...) {
                continue;
            }
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            end_time - start_time).count();
        
        stats.replay_time_sec = duration_ns / 1e9;
        if (stats.replay_time_sec > 0) {
            stats.tput_txn_per_sec = stats.committed_transactions / stats.replay_time_sec;
        }

        return stats;
    }

    static void print_stats(const ReplayStats& stats) {
        std::cout << "\n" << std::string(70, '=') << "\n";
        std::cout << "TRANSACTION LOG REPLAY STATISTICS\n";
        std::cout << std::string(70, '=') << "\n\n";

        std::cout << "  [ Transaction Counts ]\n";
        std::cout << "    Total transactions:     " << stats.total_transactions << "\n";
        std::cout << "    Committed:              " << stats.committed_transactions << "\n";
        std::cout << "    Add Limit Orders:       " << stats.add_limit_count << "\n";
        std::cout << "    Add Market Orders:      " << stats.add_market_count << "\n";
        std::cout << "    Cancellations:          " << stats.cancel_count << "\n";
        std::cout << "    Modifications:          " << stats.modify_count << "\n\n";

        std::cout << "  [ Performance ]\n";
        std::cout << "    Replay Time:            " << std::fixed << std::setprecision(3)
                  << stats.replay_time_sec << " seconds\n";
        std::cout << "    Throughput:             " << std::fixed << std::setprecision(0)
                  << stats.tput_txn_per_sec << " txn/sec\n\n";

        std::cout << std::string(70, '=') << "\n\n";
    }
};
