import pandas as pd
import numpy as np
import time
import os

def generate_ticks(num_ticks=1_000_000, ticker_id=0, start_price=150.0):
    print(f"Generating {num_ticks} ticks for ticker_id {ticker_id}...")
    
    # 1. Generate timestamps (Nanosecond resolution, roughly 1-10ms apart)
    start_time_ns = int(time.time() * 1e9)
    time_deltas = np.random.randint(1_000_000, 10_000_000, size=num_ticks)
    timestamps = start_time_ns + np.cumsum(time_deltas)
    
    # 2. Simulate random walk for the mid-price using geometric brownian motion concepts
    volatility = 0.0001
    returns = np.random.normal(0, volatility, num_ticks)
    price_multipliers = np.exp(np.cumsum(returns))
    mid_prices = start_price * price_multipliers
    
    # 3. Simulate bid-ask spread (typically 1 to 5 cents)
    spreads = np.random.uniform(0.01, 0.05, num_ticks)
    bids = np.round(mid_prices - (spreads / 2), 2)
    asks = np.round(mid_prices + (spreads / 2), 2)
    
    # 4. Simulate Level 1 order book depth
    bid_sizes = np.random.randint(100, 5000, num_ticks)
    ask_sizes = np.random.randint(100, 5000, num_ticks)
    
    # Pack into DataFrame
    df = pd.DataFrame({
        'timestamp_ns': timestamps,
        'ticker_id': ticker_id,
        'bid': bids,
        'ask': asks,
        'bid_size': bid_sizes,
        'ask_size': ask_sizes
    })
    
    return df

if __name__ == "__main__":
    os.makedirs("../data", exist_ok=True)
    file_path = "../data/raw_ticks.csv"
    
    # Generate 1 million ticks
    df = generate_ticks(1_000_000)
    
    print("Saving to CSV...")
    df.to_csv(file_path, index=False)
    print(f"Complete. Saved to {file_path}. File size: {os.path.getsize(file_path) / (1024*1024):.2f} MB")
    print("Next step: Run your C++ csv_to_bin executable on this file.")