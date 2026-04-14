#pragma once
#include "Trade.h"
#include "Order.h"
#include <fstream>
#include <string>
#include <iostream>
#include <mutex>

class Logger {
public:
    explicit Logger(const std::string& tp = "trades.csv",
                    const std::string& op = "orders.csv")
        : tout(tp), oout(op)
    {
        tout << "trade_id,buy_order_id,sell_order_id,symbol,price,quantity,timestamp_ns\n";
        oout << "event,order_id,symbol,side,type,price,quantity,status,timestamp_ns\n";
    }

    void log_trade(const Trade& t) {
        std::lock_guard<std::mutex> lk(m);
        tout << t.trade_id    << ","
                   << t.buy_order_id << ","
                   << t.sell_order_id << ","
                   << t.symbol       << ","
                   << t.price        << ","
                   << t.quantity     << ","
                   << t.timestamp    << "\n";
    }

    void log_order_event(const std::string& ev, const Order& o) {
        std::lock_guard<std::mutex> lk(m);
        oout << ev << ","
                   << o.order_id << ","
                   << o.symbol << ","
                   << (o.side == Side::BUY ? "BUY" : "SELL") << ","
                   << (o.type == OrderType::LIMIT ? "LIMIT" : "MARKET") << ","
                   << o.price << ","
                   << o.quantity << ","
                   << static_cast<int>(o.status) << ","
                   << o.timestamp << "\n";
    }

    void flush() {
        std::lock_guard<std::mutex> lk(m);
        tout.flush();
        oout.flush();
    }

private:
    std::ofstream tout;
    std::ofstream oout;
    std::mutex m;
};
