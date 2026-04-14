#pragma once
#include "Order.h"
#include <list>
#include <unordered_map>
#include <cstdint>

class PriceLevel {
public:
    explicit PriceLevel(double p) : px(p), qty(0) {}

    void add_order(Order* o) {
        queue.push_back(o);
        auto it = queue.end();
        --it;
        idx[o->order_id] = it;
        qty += o->remaining_qty();
    }

    bool remove_order(uint64_t oid) {
        auto it = idx.find(oid);
        if (it == idx.end()) return false;
        Order* o = *(it->second);
        qty -= o->remaining_qty();
        queue.erase(it->second);
        idx.erase(it);
        return true;
    }

    void reduce_front(uint64_t reduce_qty) {
        if (queue.empty()) return;
        Order* f = queue.front();
        uint64_t reduce = std::min(reduce_qty, f->remaining_qty());
        f->filled += reduce;
        qty -= reduce;
        if (f->remaining_qty() == 0) {
            f->status = OrderStatus::FILLED;
            idx.erase(f->order_id);
            queue.pop_front();
        } else {
            f->status = OrderStatus::PARTIAL;
        }
    }

    Order* front() const {
        return queue.empty() ? nullptr : queue.front();
    }

    void adjust_total(int64_t delta) {
        if (delta < 0 && static_cast<uint64_t>(-delta) > qty)
            qty = 0;
        else
            qty = static_cast<uint64_t>(static_cast<int64_t>(qty) + delta);
    }

    double   price() const { return px; }
    uint64_t total_qty()  const { return qty; }
    bool     empty()  const { return queue.empty(); }
    size_t   num_orders() const { return queue.size(); }

    const std::list<Order*>& orders() const { return queue; }

private:
    double                                               px;
    uint64_t                                             qty;
    std::list<Order*>                                    queue;
    std::unordered_map<uint64_t, std::list<Order*>::iterator> idx;
};
