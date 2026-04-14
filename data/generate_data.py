#!/usr/bin/env python3
"""
Fetch real stock data from Yahoo Finance and convert to order feed format.
Simulates realistic order sequences based on historical price movements.
"""

import csv
import random
from datetime import datetime, timedelta
from typing import List, Dict

try:
    import yfinance as yf
except ImportError:
    print("Installing yfinance...")
    import subprocess
    subprocess.check_call(["pip", "install", "yfinance"])
    import yfinance as yf


def fetch_market_data(symbols: List[str] = None, period: str = "1mo") -> Dict:
    """
    Fetch historical OHLCV data from Yahoo Finance.
    
    Args:
        symbols: List of stock symbols (defaults to tech stocks)
        period: Time period ("1mo", "3mo", "1y", etc.)
    
    Returns:
        Dictionary mapping symbol to DataFrame of OHLCV data
    """
    if symbols is None:
        symbols = ["AAPL", "MSFT", "GOOGL", "AMZN", "TSLA"]
    
    print(f"Fetching market data for {symbols} ({period})...")
    data = {}
    
    for symbol in symbols:
        try:
            df = yf.download(symbol, period=period, progress=False)
            data[symbol] = df
            print(f"  ✓ {symbol}: {len(df)} trading days")
        except Exception as e:
            print(f"  ✗ {symbol}: {e}")
    
    return data


def generate_orders_from_market_data(market_data: Dict, output_filename: str, 
                                     orders_per_day: int = 100) -> None:
    """
    Convert historical price data into realistic order sequences.
    Orders cluster around price levels from historical data with realistic spreads.
    
    Args:
        market_data: Dict from fetch_market_data()
        output_filename: Output CSV file path
        orders_per_day: Approximate orders to generate per trading day
    """
    orders = []
    order_id_counter = 1
    active_orders = {}  # order_id -> (side, price, qty)
    timestamp_ns = 1_000_000_000  # Start at 1 second
    
    # Generate orders based on price data
    for symbol, df in market_data.items():
        for date_idx, (date, row) in enumerate(df.iterrows()):
            open_px = float(row['Open'])
            high_px = float(row['High'])
            low_px = float(row['Low'])
            close_px = float(row['Close'])
            volume = int(row['Volume'])
            
            # Scale down volume to reasonable order counts
            num_orders_today = max(10, int(orders_per_day * (volume / 50_000_000)))
            
            for order_num in range(num_orders_today):
                # Random time within trading day (9:30 AM - 4:00 PM = 6.5 hours)
                seconds_in_day = random.randint(0, int(6.5 * 3600))
                timestamp_ns += seconds_in_day * 1_000_000_000
                
                # 70% ADD, 20% CANCEL, 10% MODIFY
                action_rand = random.random()
                
                if action_rand < 0.70:  # ADD
                    side = random.choice(["BUY", "SELL"])
                    
                    # Price near recent levels with some spread
                    mid_price = (open_px + close_px) / 2
                    spread = (high_px - low_px) * random.uniform(0.5, 2.0)
                    
                    if side == "BUY":
                        price = round(mid_price - spread/2 + random.uniform(-spread, spread/2), 2)
                    else:
                        price = round(mid_price + spread/2 + random.uniform(-spread/2, spread), 2)
                    
                    quantity = random.choice([10, 25, 50, 100, 250, 500, 1000])
                    order_type = random.choices(["LIMIT", "MARKET"], weights=[0.95, 0.05], k=1)[0]
                    
                    if order_type == "MARKET":
                        price = 0.0
                    
                    orders.append({
                        "timestamp_ns": timestamp_ns,
                        "order_id": order_id_counter,
                        "side": side,
                        "type": order_type,
                        "price": price,
                        "quantity": quantity,
                        "action": "ADD"
                    })
                    active_orders[order_id_counter] = (side, price, quantity)
                    order_id_counter += 1
                
                elif action_rand < 0.90 and active_orders:  # CANCEL
                    order_id = random.choice(list(active_orders.keys()))
                    side, price, qty = active_orders[order_id]
                    
                    orders.append({
                        "timestamp_ns": timestamp_ns,
                        "order_id": order_id,
                        "side": side,
                        "type": "LIMIT",
                        "price": price,
                        "quantity": qty,
                        "action": "CANCEL"
                    })
                    del active_orders[order_id]
                
                elif action_rand < 1.0 and active_orders:  # MODIFY
                    order_id = random.choice(list(active_orders.keys()))
                    side, price, qty = active_orders[order_id]
                    new_qty = random.choice([10, 25, 50, 100, 250, 500, 1000])
                    
                    orders.append({
                        "timestamp_ns": timestamp_ns,
                        "order_id": order_id,
                        "side": side,
                        "type": "LIMIT",
                        "price": price,
                        "quantity": new_qty,
                        "action": "MODIFY"
                    })
                    active_orders[order_id] = (side, price, new_qty)
    
    # Write to CSV
    with open(output_filename, 'w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=[
            "timestamp_ns", "order_id", "side", "type", "price", "quantity", "action"
        ])
        writer.writeheader()
        
        # Sort by timestamp for realistic replay
        sorted_orders = sorted(orders, key=lambda x: x['timestamp_ns'])
        writer.writerows(sorted_orders)
    
    print(f"Generated {len(orders)} orders from Yahoo Finance data → {output_filename}\n")


if __name__ == "__main__":
    # Fetch real market data from Yahoo Finance
    market_data = fetch_market_data(
        symbols=["AAPL", "MSFT", "GOOGL"],
        period="1mo"
    )
    
    if not market_data:
        print("Error: Failed to fetch market data. Check your internet connection.")
        exit(1)
    
    # Generate order feeds at different scales
    print("\nGenerating order feeds...\n")
    
    generate_orders_from_market_data(market_data, "data/orders_real_small.csv", orders_per_day=50)
    generate_orders_from_market_data(market_data, "data/orders_real_medium.csv", orders_per_day=500)
    generate_orders_from_market_data(market_data, "data/orders_real_large.csv", orders_per_day=2000)
    
    print("✓ Real market data datasets ready for benchmarking!")
