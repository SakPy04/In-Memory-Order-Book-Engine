#pragma once
#include <cstdint>
#include <string>
#include <chrono>

enum class Side : uint8_t {
    BUY  = 0,
    SELL = 1
};

enum class OrderType : uint8_t {
    LIMIT  = 0,
    MARKET = 1
};

enum class OrderStatus : uint8_t {
    OPEN      = 0,
    FILLED    = 1,
    CANCELLED = 2,
    PARTIAL   = 3
};

struct Order {
    uint64_t    order_id;
    uint64_t    timestamp;
    double      price;
    uint64_t    quantity;
    uint64_t    filled;
    Side        side;
    OrderType   type;
    OrderStatus status;
    std::string symbol;

    Order() = default;

    Order(uint64_t id, Side s, OrderType t, double p, uint64_t qty, const std::string& sym)
        : order_id(id),
          timestamp(static_cast<uint64_t>(
              std::chrono::duration_cast<std::chrono::nanoseconds>(
                  std::chrono::high_resolution_clock::now().time_since_epoch()).count())),
          price(p),
          quantity(qty),
          filled(0),
          side(s),
          type(t),
          status(OrderStatus::OPEN),
          symbol(sym)
    {}

    uint64_t remaining_qty() const { return quantity - filled; }
    bool     is_active()     const { return status == OrderStatus::OPEN || status == OrderStatus::PARTIAL; }
};
