#pragma once
#include "../include/Order.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

struct OrderRecord {
    uint64_t ts_ns;
    uint64_t oid;
    Side s;
    OrderType t;
    double p;
    uint64_t q;
    
    enum class Action : uint8_t {
        ADD = 0,
        CANCEL = 1,
        MODIFY = 2
    };
    Action a;
};

class OrderFeedParser {
public:
    explicit OrderFeedParser(const std::string& fn) {
        load(fn);
    }

    const std::vector<OrderRecord>& records() const {
        return recs_;
    }

    size_t size() const {
        return recs_.size();
    }

private:
    std::vector<OrderRecord> recs_;

    static std::string trim(const std::string& str) {

        auto st = str.begin();
        while (st != str.end() && std::isspace(*st)) {
            ++st;
        }
        auto en = str.end();
        do {
            --en;
        } while (std::distance(st, en) > 0 && std::isspace(*en));
        return std::string(st, en + 1);
    }

    void load(const std::string& fn) {
        std::ifstream f(fn);
        if (!f.is_open()) {
            throw std::runtime_error("Cannot open file: " + fn);
        }

        std::string l;
        int ln = 0;

        if (std::getline(f, l)) {
            ln++;
            if (l.find("timestamp_ns") != std::string::npos) {

            } else {
                parse_line(l, ln);
            }
        }

        while (std::getline(f, l)) {
            ln++;
            if (l.empty()) continue;
            parse_line(l, ln);
        }
    }

    void parse_line(const std::string& l, int ln) {
        OrderRecord r;
        std::string ss, st, as;

        try {
            std::string fd;
            std::vector<std::string> fs;
            
            std::stringstream sp(l);
            while (std::getline(sp, fd, ',')) {
                fs.push_back(trim(fd));
            }

            
            if (fs.size() < 7) {
                throw std::runtime_error("Expected 7 fields, got " + std::to_string(fs.size()));
            }
            
            r.ts_ns = std::stoull(fs[0]);
            r.oid = std::stoull(fs[1]);
            ss = fs[2];
            st = fs[3];
            r.p = std::stod(fs[4]);
            r.q = std::stoull(fs[5]);
            as = fs[6];

            if (ss == "BUY") r.s = Side::BUY;
            else if (ss == "SELL") r.s = Side::SELL;
            else throw std::runtime_error("Invalid side: '" + ss + "'");

            if (st == "LIMIT") r.t = OrderType::LIMIT;
            else if (st == "MARKET") r.t = OrderType::MARKET;
            else throw std::runtime_error("Invalid type: '" + st + "'");

            if (as == "ADD") r.a = OrderRecord::Action::ADD;
            else if (as == "CANCEL") r.a = OrderRecord::Action::CANCEL;
            else if (as == "MODIFY") r.a = OrderRecord::Action::MODIFY;
            else throw std::runtime_error("Invalid action: '" + as + "'");

            recs_.push_back(r);
        } catch (const std::exception& e) {
            throw std::runtime_error("Parse error at line " + std::to_string(ln) + ": " + e.what());
        }
    }
};
