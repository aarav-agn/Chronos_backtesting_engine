import sys
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

# Import the compiled C++ engine
try:
    import chronos_core
except ImportError:
    print("Error: Could not find chronos_core. Did you run 'make' via CMake?")
    sys.exit(1)

def main():
    print("Initializing Chronos C++ Core...")
    data_file = "../data/market_data.bin"
    
    # 1. Execute the native C++ engine
    fills = chronos_core.run_backtest(
        data_path=data_file, 
        starting_capital=100000.0, 
        commission_rate=0.0001
    )
    
    if not fills:
        print("Backtest finished. No trades executed.")
        return

    # 2. Convert C++ structs to a Pandas DataFrame
    print(f"Engine returned {len(fills)} executions. Building analytics...")
    df = pd.DataFrame([{
        'timestamp_ns': f.timestamp_ns,
        'ticker_id': f.ticker_id,
        'price': f.execution_price,
        'quantity': f.quantity,
        'commission': f.commission_paid
    } for f in fills])

    # 3. Calculate Cash Flow (Fixing the .loc bug)
    df['trade_value'] = df['price'] * df['quantity']
    
    # Simulate buying and selling by alternating cash flow direction
    # Even rows (0, 2, 4...): Buying (Cash Outflow) -> negative
    # Odd rows (1, 3, 5...): Selling (Cash Inflow) -> positive
    directions = np.where(df.index % 2 == 0, -1, 1)
    df['cash_flow'] = (df['trade_value'] * directions) - df['commission']
    
    # Keep a running total of the account balance
    df['cumulative_cash'] = 100000.0 + df['cash_flow'].cumsum()

    # Now set the datetime index for plotting
    df['datetime'] = pd.to_datetime(df['timestamp_ns'], unit='ns')
    df.set_index('datetime', inplace=True)

    # Calculate Sharpe Ratio 
    daily_equity = df['cumulative_cash'].resample('D').last().ffill()
    daily_returns = daily_equity.pct_change().dropna()
    
    if len(daily_returns) > 1:
        sharpe_ratio = (daily_returns.mean() / daily_returns.std()) * np.sqrt(252)
    else:
        sharpe_ratio = 0.0 # Not enough days to calculate variance

    print("\n=== Backtest Results ===")
    print(f"Total Trades : {len(df)}")
    print(f"Final Equity : ${df['cumulative_cash'].iloc[-1]:.2f}")
    print(f"Sharpe Ratio : {sharpe_ratio:.2f}")

    # 4. Plot Equity Curve
    plt.figure(figsize=(12, 6))
    plt.plot(df.index, df['cumulative_cash'], label='Strategy Equity', color='blue', marker='o')
    plt.title('Chronos Backtest: Equity Curve')
    plt.xlabel('Time')
    plt.ylabel('Account Value ($)')
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.savefig('equity_curve.png')
    print("Saved equity curve to 'equity_curve.png'.")

if __name__ == "__main__":
    main()