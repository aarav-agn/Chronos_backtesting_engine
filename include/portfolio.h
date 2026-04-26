#pragma once
#include <array>
#include <iostream>
#include "types.h"

class PortfolioManager {
private:
    double initial_capital;
    double current_cash;
    
    // Inventory tracking
    std::array<int32_t, MAX_TICKERS> positions{};       // Signed quantity (negative means short)
    std::array<double, MAX_TICKERS> average_price{};    // Volume-weighted average price (VWAP)

public:
    explicit PortfolioManager(double capital = 100000.0) 
        : initial_capital(capital), current_cash(capital) {
        positions.fill(0);
        average_price.fill(0.0);
    }

    // Process a confirmed execution
    void on_fill(const FillEvent& fill) {
        if (fill.ticker_id >= MAX_TICKERS) return;

        double fill_cost = fill.execution_price * fill.quantity;
        
        // Deduct commission
        current_cash -= fill.commission_paid;

        // Update Cash and Position (Assuming LONG for this snippet)
        // In a full implementation, you'd check if this is an opening or closing trade
        // to correctly calculate realized vs unrealized PnL.
        current_cash -= fill_cost; 
        
        int32_t current_qty = positions[fill.ticker_id];
        double current_vwap = average_price[fill.ticker_id];

        // Recalculate VWAP
        double total_value = (current_qty * current_vwap) + fill_cost;
        positions[fill.ticker_id] += fill.quantity;
        average_price[fill.ticker_id] = total_value / positions[fill.ticker_id];
    }

    // Print end-of-test summary
    void print_summary() const {
        std::cout << "--- Backtest Summary ---" << std::endl;
        std::cout << "Starting Capital: $" << initial_capital << std::endl;
        std::cout << "Ending Cash:      $" << current_cash << std::endl;
        // Unrealized PnL calculation would require the latest market tick prices here
    }
};