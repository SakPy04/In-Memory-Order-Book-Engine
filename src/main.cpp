#include "../include/OrderBook.h"
#include "../include/Logger.h"
#include <iostream>
#include <iomanip>

void print_trade(const Trade& t) {
    std::cout << "  TRADE => id=" << t.trade_id
              << " buy=" << t.buy_order_id
              << " sell=" << t.sell_order_id
              << " price=" << std::fixed << std::setprecision(2) << t.price
              << " qty=" << t.quantity << "\n";
}

void run_trades(OrderBook& book, const std::vector<Trade>& trades) {
    for (const auto& t : trades) print_trade(t);
}

int main() {
    std::cout << "==============================================\n";
    std::cout << " High-Performance In-Memory Order Book Demo  \n";
    std::cout << "==============================================\n\n";

    OrderBook book("AAPL");
    Logger logger("trades.csv", "orders.csv");

    std::cout << "Step 1: Inserting resting orders (no matches expected)\n";
    book.add_limit_order(1,  Side::BUY,  149.50, 100);
    book.add_limit_order(2,  Side::BUY,  149.00, 200);

    book.add_limit_order(3,  Side::BUY,  148.50, 150);
    book.add_limit_order(4,  Side::SELL, 150.00, 100);
    book.add_limit_order(5,  Side::SELL, 150.50, 200);
    book.add_limit_order(6,  Side::SELL, 151.00, 150);
    book.print(5);

    std::cout << "Step 2: Incoming SELL at 149.50 (matches best bid)\n";
    auto trades = book.add_limit_order(7, Side::SELL, 149.50, 60);
    run_trades(book, trades);
    for (auto& t : trades) logger.log_trade(t);

    book.print(5);

    std::cout << "Step 3: Large BUY sweeps asks at 150.00 and 150.50\n";
    trades = book.add_limit_order(8, Side::BUY, 150.50, 350);
    run_trades(book, trades);
    for (auto& t : trades) logger.log_trade(t);
    book.print(5);

    std::cout << "Step 4: Market BUY for 100 shares\n";
    book.add_limit_order(9, Side::SELL, 151.10, 200);
    trades = book.add_market_order(10, Side::BUY, 100);
    run_trades(book, trades);

    for (auto& t : trades) logger.log_trade(t);
    book.print(5);

    std::cout << "Step 5: Cancel orders 2 and 3\n";
    book.cancel_order(2);
    book.cancel_order(3);
    book.print(5);

    std::cout << "Step 6: FIFO — three orders at same price, partial match\n";
    OrderBook book2("MSFT");
    book2.add_limit_order(1, Side::BUY, 300.0, 10);
    book2.add_limit_order(2, Side::BUY, 300.0, 10);

    book2.add_limit_order(3, Side::BUY, 300.0, 10);
    trades = book2.add_limit_order(4, Side::SELL, 300.0, 15);
    std::cout << "  Expect: order 1 fully filled, order 2 partially filled\n";
    run_trades(book2, trades);
    book2.print(3);

    logger.flush();
    std::cout << "Logs written to trades.csv and orders.csv\n";
    std::cout << "\nDemo complete.\n";
    return 0;
}
