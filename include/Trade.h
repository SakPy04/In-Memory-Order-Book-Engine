#pragma once
#include <cstdint>
#include <string>

struct Trade {
    uint64_t    trade_id;
    uint64_t    buy_order_id;
    uint64_t    sell_order_id;
    double      price;
    uint64_t    quantity;
    uint64_t    timestamp;
    std::string symbol;

    Trade(uint64_t tid, uint64_t bid, uint64_t sid,
          double p, uint64_t qty, uint64_t ts, const std::string& sym)
        : trade_id(tid), buy_order_id(bid), sell_order_id(sid),
          price(p), quantity(qty), timestamp(ts), symbol(sym) {}
};
