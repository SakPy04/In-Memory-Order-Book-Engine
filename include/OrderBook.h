#pragma once
#include "Order.h"
#include "PriceLevel.h"
#include "Trade.h"
#include "TransactionLog.h"
#include <map>
#include <unordered_map>
#include <vector>
#include <memory>
#include <functional>
#include <stdexcept>
#include <iostream>
#include <iomanip>
#include <sstream>

class OrderBook {
public:
    using TradeCallback = std::function<void(const Trade&)>;

    explicit OrderBook(const std::string& sym, 
                       const std::string& jpath = "")
        : sym(sym), next_tid(1) {
        if (!jpath.empty()) {
            journal = std::make_unique<TransactionLog>(jpath);
            recover();
        }
    }

    std::vector<Trade> add_limit_order(uint64_t oid, Side s,
                                       double p, uint64_t q) {
        if (q == 0) throw std::invalid_argument("Quantity must be > 0");
        if (p   <= 0) throw std::invalid_argument("Price must be > 0");
        if (orders.count(oid))
            throw std::invalid_argument("Duplicate order_id");

        uint64_t xid = 0;
        if (journal) xid = journal->log_add_limit_order(oid, s, p, q);

        try {
            auto* o = new Order(oid, s, OrderType::LIMIT, p, q, sym);
            pool.emplace_back(o);
            orders[oid] = o;

            std::vector<Trade> t = match(o);

            if (o->is_active()) {
                if (s == Side::BUY) {
                    bids.emplace(std::piecewise_construct,
                                  std::forward_as_tuple(p),
                                  std::forward_as_tuple(p))
                         .first->second.add_order(o);
                } else {
                    asks.emplace(std::piecewise_construct,
                                  std::forward_as_tuple(p),
                                  std::forward_as_tuple(p))
                         .first->second.add_order(o);
                }
            }

            if (journal) journal->commit(xid);
            return t;
        } catch (const std::exception&) {
            throw;
        }
    }

    std::vector<Trade> add_market_order(uint64_t oid, Side s, uint64_t q) {
        if (q == 0) throw std::invalid_argument("Quantity must be > 0");
        if (orders.count(oid))
            throw std::invalid_argument("Duplicate order_id");

        uint64_t xid = 0;
        if (journal) xid = journal->log_add_market_order(oid, s, q);

        try {
            double p = (s == Side::BUY) ? 1e18 : 0.0;
            auto* o = new Order(oid, s, OrderType::MARKET, p, q, sym);
            pool.emplace_back(o);
            orders[oid] = o;

            std::vector<Trade> t = match(o);

            if (o->is_active()) o->status = OrderStatus::CANCELLED;

            if (journal) journal->commit(xid);
            return t;
        } catch (const std::exception&) {
            throw;
        }
    }

    bool cancel_order(uint64_t oid) {
        auto it = orders.find(oid);
        if (it == orders.end()) return false;

        Order* o = it->second;
        if (!o->is_active()) return false;

        uint64_t xid = 0;
        if (journal) xid = journal->log_cancel_order(oid);

        try {
            double p = o->price;
            if (o->side == Side::BUY) {
                auto lit = bids.find(p);
                if (lit != bids.end()) {
                    lit->second.remove_order(oid);
                    if (lit->second.empty()) bids.erase(lit);
                }
            } else {
                auto lit = asks.find(p);
                if (lit != asks.end()) {
                    lit->second.remove_order(oid);
                    if (lit->second.empty()) asks.erase(lit);
                }
            }
            o->status = OrderStatus::CANCELLED;

            if (journal) journal->commit(xid);
            return true;
        } catch (const std::exception&) {
            throw;
        }
    }

    bool modify_quantity(uint64_t oid, uint64_t nq) {
        auto it = orders.find(oid);
        if (it == orders.end()) return false;
        Order* o = it->second;
        if (!o->is_active()) return false;

        uint64_t xid = 0;
        if (journal) xid = journal->log_modify_quantity(oid, nq);

        try {
            if (nq <= o->filled) {
                return cancel_order(oid);
            }
            double p = o->price;
            uint64_t old_rem = o->remaining_qty();
            o->quantity = nq;
            uint64_t new_rem = o->remaining_qty();

            auto adj = [&](auto& sm) {
                auto lit = sm.find(p);
                if (lit != sm.end()) {
                    lit->second.adjust_total(new_rem - old_rem);
                }
            };
            if (o->side == Side::BUY) adj(bids); else adj(asks);

            if (journal) journal->commit(xid);
            return true;
        } catch (const std::exception&) {
            throw;
        }
    }

    double best_bid() const {
        return bids.empty() ? 0.0 : bids.begin()->first;
    }

    double best_ask() const {
        return asks.empty() ? 0.0 : asks.begin()->first;
    }

    double spread() const {
        if (bids.empty() || asks.empty()) return -1.0;
        return best_ask() - best_bid();
    }

    double mid_price() const {
        if (bids.empty() || asks.empty()) return -1.0;
        return (best_bid() + best_ask()) / 2.0;
    }

    uint64_t total_bid_volume() const {
        uint64_t v = 0;
        for (auto& [p, lvl] : bids) v += lvl.total_qty();
        return v;
    }

    uint64_t total_ask_volume() const {
        uint64_t v = 0;
        for (auto& [p, lvl] : asks) v += lvl.total_qty();
        return v;
    }

    Order* get_order(uint64_t oid) const {
        auto it = orders.find(oid);
        return it == orders.end() ? nullptr : it->second;
    }

    size_t num_bid_levels() const { return bids.size(); }
    size_t num_ask_levels() const { return asks.size(); }
    const std::string& symbol() const { return sym; }

    void print(int d = 5) const {
        std::cout << "\n=== Order Book: " << sym << " ===\n";
        std::cout << std::setw(12) << "Price"
                  << std::setw(12) << "Qty"
                  << std::setw(10) << "Orders" << "\n";
        std::cout << std::string(36, '-') << "\n";

        std::vector<std::pair<double,const PriceLevel*>> al;
        for (auto& [p, lvl] : asks) al.emplace_back(p, &lvl);
        int as = std::max(0, (int)al.size() - d);
        for (int i = (int)al.size()-1; i >= as; --i) {
            std::cout << "\033[31m"
                      << std::fixed << std::setprecision(4)
                      << std::setw(12) << al[i].first
                      << std::setw(12) << al[i].second->total_qty()
                      << std::setw(10) << al[i].second->num_orders()
                      << "\033[0m\n";
        }
        std::cout << std::string(36, '-') << "  spread: "
                  << std::fixed << std::setprecision(4) << spread() << "\n";
        int c = 0;
        for (auto& [p, lvl] : bids) {
            if (c++ >= d) break;
            std::cout << "\033[32m"
                      << std::fixed << std::setprecision(4)
                      << std::setw(12) << p
                      << std::setw(12) << lvl.total_qty()
                      << std::setw(10) << lvl.num_orders()
                      << "\033[0m\n";
        }
        std::cout << "\n";
    }

private:
    void recover() {
        if (!journal) return;

        auto txns = journal->recover();
        
        for (const auto& t : txns) {
            try {
                apply_txn(t);
            } catch (const std::exception& e) {
                std::cerr << "Warning: Failed to apply transaction " << t.txn_id
                          << " during recovery: " << e.what() << "\n";
            }
        }
    }

    void apply_txn(const TransactionLog::Transaction& t) {
        if (t.data.empty()) return;

        std::istringstream iss(t.data);
        std::string ots;
        std::getline(iss, ots, '|');
        
        int oti = std::stoi(ots);
        auto ot = static_cast<TransactionLog::OperationType>(oti);

        switch (ot) {
            case TransactionLog::OperationType::ADD_LIMIT_ORDER: {
                uint64_t oid;
                int si;
                double p;
                uint64_t q;
                char d;
                iss >> oid >> d >> si >> d >> p >> d >> q;
                
                auto s = static_cast<Side>(si);
                no_log([&]() {
                    add_limit_order(oid, s, p, q);
                });
                break;
            }
            case TransactionLog::OperationType::ADD_MARKET_ORDER: {
                uint64_t oid;
                int si;
                uint64_t q;
                char d;
                iss >> oid >> d >> si >> d >> q;
                
                auto s = static_cast<Side>(si);
                no_log([&]() {
                    add_market_order(oid, s, q);
                });
                break;
            }
            case TransactionLog::OperationType::CANCEL_ORDER: {
                uint64_t oid;
                iss >> oid;
                no_log([&]() {
                    cancel_order(oid);
                });
                break;
            }
            case TransactionLog::OperationType::MODIFY_QUANTITY: {
                uint64_t oid;
                uint64_t nq;
                char d;
                iss >> oid >> d >> nq;
                no_log([&]() {
                    modify_quantity(oid, nq);
                });
                break;
            }
            case TransactionLog::OperationType::MATCH:
                break;
        }
    }

    template<typename Func>
    void no_log(Func&& fn) {
        auto sj = std::move(journal);
        fn();
        journal = std::move(sj);
    }

    std::vector<Trade> match(Order* aggr) {
        std::vector<Trade> t;

        auto try_m = [&](auto& ps) {
            while (!ps.empty() && aggr->is_active()) {
                auto lit = ps.begin();
                double pp = lit->first;

                if (aggr->side == Side::BUY) {
                    if (aggr->price < pp) break;
                } else {
                    if (aggr->price > pp) break;
                }

                PriceLevel& lvl = lit->second;
                while (!lvl.empty() && aggr->is_active()) {
                    Order* p = lvl.front();
                    uint64_t fq = std::min(aggr->remaining_qty(),
                                                 p->remaining_qty());

                    uint64_t ts = static_cast<uint64_t>(
                        std::chrono::duration_cast<std::chrono::nanoseconds>(
                            std::chrono::high_resolution_clock::now().time_since_epoch()).count());

                    uint64_t bid = (aggr->side == Side::BUY)  ? aggr->order_id : p->order_id;
                    uint64_t ask = (aggr->side == Side::SELL) ? aggr->order_id : p->order_id;
                    t.emplace_back(next_tid++, bid, ask,
                                        pp, fq, ts, sym);

                    aggr->filled += fq;
                    if (aggr->remaining_qty() == 0)
                        aggr->status = OrderStatus::FILLED;
                    else
                        aggr->status = OrderStatus::PARTIAL;

                    lvl.reduce_front(fq);
                }

                if (lvl.empty()) ps.erase(lit);
            }
        };

        if (aggr->side == Side::BUY)  try_m(asks);
        else                                try_m(bids);

        return t;
    }

    std::string sym;
    uint64_t next_tid;

    std::map<double, PriceLevel, std::greater<double>> bids;
    std::map<double, PriceLevel> asks;
    std::unordered_map<uint64_t, Order*> orders;
    std::vector<std::unique_ptr<Order>> pool;
    std::unique_ptr<TransactionLog> journal;
};
