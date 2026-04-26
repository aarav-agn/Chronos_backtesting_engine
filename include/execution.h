#pragma once
#include <array>
#include <optional>
#include "types.h"
#include "ring_buffer.h"

// Assuming a universe of up to 1024 tradable assets for O(1) lookups
constexpr size_t MAX_TICKERS = 1024; 

class ExecutionHandler {
private:
    // Fixed-size array to store pending orders. Zero dynamic allocation.
    std::array<std::optional<OrderEvent>, MAX_TICKERS> pending_orders;
    double commission_rate;

public:
    explicit ExecutionHandler(double comm_rate = 0.001) : commission_rate(comm_rate) {}

    // 1. Receive order from the strategy and queue it
    void on_order(const OrderEvent& order) {
        if (order.ticker_id < MAX_TICKERS) {
            pending_orders[order.ticker_id] = order;
        }
    }

    // 2. Evaluate pending orders against incoming market data
    void on_tick(const TickEvent& tick, EventBus<65536>& bus) {
        if (tick.ticker_id >= MAX_TICKERS) return;

        auto& pending = pending_orders[tick.ticker_id];
        if (!pending.has_value()) return; 

        OrderEvent order = pending.value();
        double fill_price = 0.0;

        // Spread Crossing Logic
        if (order.direction == 1) { // LONG - Buy at the Ask
            fill_price = tick.ask;
            // Basic market impact: if order is larger than ask_size, penalize price (slippage)
            if (order.quantity > tick.ask_size) {
                fill_price += 0.01; 
            }
        } else if (order.direction == -1) { // SHORT - Sell at the Bid
            fill_price = tick.bid;
            if (order.quantity > tick.bid_size) {
                fill_price -= 0.01;
            }
        }

        // Calculate commission
        double notional_value = fill_price * order.quantity;
        double commission = notional_value * commission_rate;

        // Emit the Fill Event
        Event fill_event;
        fill_event.type = EventType::FILL;
        fill_event.fill = {
            tick.timestamp_ns,
            tick.ticker_id,
            fill_price,
            order.quantity,
            commission
        };

        bus.push(fill_event);

        // Clear the filled order
        pending.reset();
    }
};