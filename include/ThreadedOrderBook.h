#pragma once
#include "OrderBook.h"
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <vector>

class OrderRequest {
public:
    enum class Type {
        ADD_LIMIT,
        ADD_MARKET,
        CANCEL,
        MODIFY,
        SHUTDOWN
    };

    Type type;
    uint64_t order_id;
    Side side;
    OrderType order_type;
    double price;
    uint64_t quantity;
    uint64_t new_quantity;

    OrderRequest() = default;
};

class ThreadedOrderBook {
public:
    explicit ThreadedOrderBook(const std::string& sym, const std::string& jpath = "", int n_workers = 1)
        : ob(sym, jpath), num_workers(n_workers), running(true), processed(0) {
        workers.reserve(n_workers);
        for (int i = 0; i < n_workers; ++i) {
            workers.emplace_back(&ThreadedOrderBook::worker_loop, this);
        }
    }

    ~ThreadedOrderBook() {
        shutdown();
    }

    uint64_t add_limit_order_async(uint64_t oid, Side s, double p, uint64_t q) {
        OrderRequest req;
        req.type = OrderRequest::Type::ADD_LIMIT;
        req.order_id = oid;
        req.side = s;
        req.price = p;
        req.quantity = q;
        return enqueue(req);
    }

    uint64_t add_market_order_async(uint64_t oid, Side s, uint64_t q) {
        OrderRequest req;
        req.type = OrderRequest::Type::ADD_MARKET;
        req.order_id = oid;
        req.side = s;
        req.quantity = q;
        return enqueue(req);
    }

    uint64_t cancel_order_async(uint64_t oid) {
        OrderRequest req;
        req.type = OrderRequest::Type::CANCEL;
        req.order_id = oid;
        return enqueue(req);
    }

    uint64_t modify_quantity_async(uint64_t oid, uint64_t nq) {
        OrderRequest req;
        req.type = OrderRequest::Type::MODIFY;
        req.order_id = oid;
        req.new_quantity = nq;
        return enqueue(req);
    }

    std::vector<Trade> add_limit_order_sync(uint64_t oid, Side s, double p, uint64_t q) {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.add_limit_order(oid, s, p, q);
    }

    std::vector<Trade> add_market_order_sync(uint64_t oid, Side s, uint64_t q) {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.add_market_order(oid, s, q);
    }

    bool cancel_order_sync(uint64_t oid) {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.cancel_order(oid);
    }

    bool modify_quantity_sync(uint64_t oid, uint64_t nq) {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.modify_quantity(oid, nq);
    }

    double best_bid() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.best_bid();
    }

    double best_ask() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.best_ask();
    }

    double mid_price() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.mid_price();
    }

    uint64_t total_bid_volume() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.total_bid_volume();
    }

    uint64_t total_ask_volume() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.total_ask_volume();
    }

    size_t num_bid_levels() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.num_bid_levels();
    }

    size_t num_ask_levels() const {
        std::lock_guard<std::mutex> lk(ob_lock);
        return ob.num_ask_levels();
    }

    void print(int d = 5) const {
        std::lock_guard<std::mutex> lk(ob_lock);
        ob.print(d);
    }

    void wait_for_all() {
        for (;;) {
            {
                std::lock_guard<std::mutex> lk(q_lock);
                if (queue.empty()) break;
            }
            std::this_thread::yield();
        }
    }

    uint64_t get_processed_count() const {
        return processed.load();
    }

private:
    OrderBook ob;
    int num_workers;
    std::atomic<bool> running;
    std::atomic<uint64_t> processed;
    std::vector<std::thread> workers;
    
    std::queue<OrderRequest> queue;
    mutable std::mutex q_lock;
    mutable std::mutex ob_lock;
    std::condition_variable cv;

    uint64_t enqueue(const OrderRequest& req) {
        {
            std::lock_guard<std::mutex> lk(q_lock);
            queue.push(req);
        }
        cv.notify_one();
        return 1;
    }

    void worker_loop() {
        while (running.load()) {
            OrderRequest req;
            {
                std::unique_lock<std::mutex> lk(q_lock);
                cv.wait(lk, [this]() { return !queue.empty() || !running.load(); });
                
                if (!running.load() && queue.empty()) break;
                
                if (queue.empty()) continue;
                
                req = queue.front();
                queue.pop();
            }

            if (req.type == OrderRequest::Type::SHUTDOWN) {
                break;
            }

            {
                std::lock_guard<std::mutex> lk(ob_lock);
                try {
                    switch (req.type) {
                        case OrderRequest::Type::ADD_LIMIT:
                            ob.add_limit_order(req.order_id, req.side, req.price, req.quantity);
                            break;
                        case OrderRequest::Type::ADD_MARKET:
                            ob.add_market_order(req.order_id, req.side, req.quantity);
                            break;
                        case OrderRequest::Type::CANCEL:
                            ob.cancel_order(req.order_id);
                            break;
                        case OrderRequest::Type::MODIFY:
                            ob.modify_quantity(req.order_id, req.new_quantity);
                            break;
                        default:
                            break;
                    }
                } catch (...) {}
            }

            processed.fetch_add(1);
        }
    }

    void shutdown() {
        running.store(false);
        for (int i = 0; i < num_workers; ++i) {
            OrderRequest req;
            req.type = OrderRequest::Type::SHUTDOWN;
            enqueue(req);
        }
        cv.notify_all();
        
        for (auto& t : workers) {
            if (t.joinable()) t.join();
        }
    }
};
