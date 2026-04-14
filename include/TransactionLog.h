#pragma once
#include "Order.h"
#include "Trade.h"
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <memory>
#include <mutex>
#include <iomanip>
#include <unordered_map>

class TransactionLog {
public:
    enum class OperationType : uint8_t {
        ADD_LIMIT_ORDER = 0,
        ADD_MARKET_ORDER = 1,
        CANCEL_ORDER = 2,
        MODIFY_QUANTITY = 3,
        MATCH = 4
    };

    struct Transaction {
        uint64_t txn_id;
        OperationType op_type;
        std::string data;
        bool committed;
    };

    explicit TransactionLog(const std::string& jp = "orderbook.journal")
        : jpath(jp), txn_cnt(0) {
        jf.open(jp, std::ios::app);
        if (!jf) {
            throw std::runtime_error("Failed to open journal: " + jp);
        }
        recover_cnt();
    }

    ~TransactionLog() {
        if (jf) jf.close();
    }

    uint64_t log_add_limit_order(uint64_t oid, Side s, double p, uint64_t q) {
        std::lock_guard<std::mutex> lk(m);
        uint64_t xid = ++txn_cnt;
        
        std::ostringstream oss;
        oss << (int)OperationType::ADD_LIMIT_ORDER << "|"
            << oid << "|"
            << (int)s << "|"
            << std::fixed << std::setprecision(10) << p << "|"
            << q;
        
        write(xid, oss.str());
        return xid;
    }

    uint64_t log_add_market_order(uint64_t oid, Side s, uint64_t q) {
        std::lock_guard<std::mutex> lk(m);
        uint64_t xid = ++txn_cnt;
        
        std::ostringstream oss;
        oss << (int)OperationType::ADD_MARKET_ORDER << "|"
            << oid << "|"
            << (int)s << "|"
            << q;
        
        write(xid, oss.str());
        return xid;
    }

    uint64_t log_cancel_order(uint64_t oid) {
        std::lock_guard<std::mutex> lk(m);
        uint64_t xid = ++txn_cnt;
        
        std::ostringstream oss;
        oss << (int)OperationType::CANCEL_ORDER << "|" << oid;
        
        write(xid, oss.str());
        return xid;
    }

    uint64_t log_modify_quantity(uint64_t oid, uint64_t nq) {
        std::lock_guard<std::mutex> lk(m);
        uint64_t xid = ++txn_cnt;
        
        std::ostringstream oss;
        oss << (int)OperationType::MODIFY_QUANTITY << "|"
            << oid << "|"
            << nq;
        
        write(xid, oss.str());
        return xid;
    }

    uint64_t log_match(const Trade& t) {
        std::lock_guard<std::mutex> lk(m);
        uint64_t xid = ++txn_cnt;
        
        std::ostringstream oss;
        oss << (int)OperationType::MATCH << "|"
            << t.trade_id << "|"
            << t.buy_order_id << "|"
            << t.sell_order_id << "|"
            << std::fixed << std::setprecision(10) << t.price << "|"
            << t.quantity << "|"
            << t.timestamp;
        
        write(xid, oss.str());
        return xid;
    }

    void commit(uint64_t xid) {
        std::lock_guard<std::mutex> lk(m);
        jf << "COMMIT|" << xid << "\n";
        jf.flush();
    }

    std::vector<Transaction> recover() {
        std::lock_guard<std::mutex> lk(m);
        std::vector<Transaction> ct;
        
        std::ifstream ifs(jpath);
        if (!ifs) return ct;
        
        std::unordered_map<uint64_t, Transaction> pend;
        std::string line;
        
        while (std::getline(ifs, line)) {
            if (line.empty()) continue;
            
            if (line.substr(0, 7) == "COMMIT|") {
                uint64_t xid = std::stoull(line.substr(7));
                if (pend.count(xid)) {
                    pend[xid].committed = true;
                    ct.push_back(pend[xid]);
                    pend.erase(xid);
                }
            } else {
                size_t pp = line.find('|');
                if (pp != std::string::npos) {
                    uint64_t xid = std::stoull(line.substr(0, pp));
                    std::string d = line.substr(pp + 1);
                    
                    Transaction t;
                    t.txn_id = xid;
                    t.data = d;
                    t.committed = false;
                    
                    pend[xid] = t;
                }
            }
        }
        
        return ct;
    }

    uint64_t cnt() const {
        std::lock_guard<std::mutex> lk(m);
        return txn_cnt;
    }

private:
    void write(uint64_t xid, const std::string& d) {
        jf << xid << "|" << d << "\n";
        jf.flush();
    }

    void recover_cnt() {
        std::lock_guard<std::mutex> lk(m);
        std::ifstream ifs(jpath);
        if (!ifs) return;
        
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.empty() || line.substr(0, 7) == "COMMIT|") continue;
            
            size_t pp = line.find('|');
            if (pp != std::string::npos) {
                try {
                    uint64_t xid = std::stoull(line.substr(0, pp));
                    txn_cnt = std::max(txn_cnt, xid);
                } catch (...) {
                }
            }
        }
    }

    std::string jpath;
    uint64_t txn_cnt;
    std::ofstream jf;
    mutable std::mutex m;
};
