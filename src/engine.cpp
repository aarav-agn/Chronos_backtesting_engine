#include <iostream>
#include <chrono>
#include <iomanip>

// Include our custom headers
#include "types.h"
#include "ring_buffer.h"
#include "mmap_reader.h"
#include "execution.h"
#include "portfolio.h"

// -------------------------------------------------------------------------
// The Strategy Interface & Concrete Implementation
// -------------------------------------------------------------------------

class Strategy {
public:
    virtual ~Strategy() = default;
    virtual void on_tick(const TickEvent& tick, EventBus<65536>& bus) = 0;
};

// A simple momentum strategy to test the engine's event flow.
// Buys when the ask drops below a threshold, sells when the bid rises above a threshold.
class TestMomentumStrategy : public Strategy {
private:
    bool in_position = false;

public:
    void on_tick(const TickEvent& tick, EventBus<65536>& bus) override {
        // Arbitrary logic for demonstration
        if (!in_position && tick.ask < 150.00) {
            Event signal_event;
            signal_event.type = EventType::SIGNAL;
            signal_event.signal = {tick.timestamp_ns, tick.ticker_id, 1}; // 1 = LONG
            bus.push(signal_event);
            in_position = true;
        } 
        else if (in_position && tick.bid > 155.00) {
            Event signal_event;
            signal_event.type = EventType::SIGNAL;
            signal_event.signal = {tick.timestamp_ns, tick.ticker_id, -1}; // -1 = SHORT/SELL
            bus.push(signal_event);
            in_position = false;
        }
    }
};

// -------------------------------------------------------------------------
// The Core Engine Orchestrator
// -------------------------------------------------------------------------

int main() {
    std::cout << "=========================================\n";
    std::cout << " Chronos HFT Backtesting Engine v2.0     \n";
    std::cout << "=========================================\n\n";

    // 1. Initialize Event Bus (Size MUST be a power of 2)
    EventBus<65536> event_bus; 
    
    // 2. Initialize Infrastructure & State Managers
    // Note: Ensure you have generated this binary file using the csv_to_bin tool first.
    std::string data_path = "data/market_data.bin";
    
    try {
        MmapReader tick_stream(data_path);
        TestMomentumStrategy strategy;
        ExecutionHandler broker(0.0001);       // 1 bps commission model
        PortfolioManager portfolio(100000.0);  // $100,000 starting capital
        
        TickEvent current_tick;
        Event current_event;

        std::cout << "[SYSTEM] Infrastructure loaded. Mmap active.\n";
        std::cout << "[SYSTEM] Starting deterministic hot loop...\n\n";

        // Start performance timer
        auto start_time = std::chrono::high_resolution_clock::now();
        size_t ticks_processed = 0;

        // 3. The Central Event Loop (Zero Allocation Hot Path)
        while (tick_stream.read_next(current_tick)) {
            ticks_processed++;

            // Inject the raw market tick into the system
            Event tick_event;
            tick_event.type = EventType::TICK;
            tick_event.tick = current_tick;
            event_bus.push(tick_event);

            // Process the cascade of events triggered by this tick
            while (event_bus.pop(current_event)) {
                switch (current_event.type) {
                    
                    case EventType::TICK:
                        // 1. Strategy analyzes the tick for trading signals
                        strategy.on_tick(current_event.tick, event_bus);
                        
                        // 2. Broker updates its internal order book and checks for spread crossing
                        broker.on_tick(current_event.tick, event_bus); 
                        break;
                    
                    case EventType::SIGNAL: {
                        // Risk Manager / Order Router: Converts Strategy Signal to a firm Order
                        // In a more complex system, this would check buying power first.
                        Event order_event;
                        order_event.type = EventType::ORDER;
                        order_event.order = {
                            current_event.signal.timestamp_ns,
                            current_event.signal.ticker_id,
                            current_event.signal.direction,
                            100 // Standardize lot size for this test
                        };
                        event_bus.push(order_event);
                        break;
                    }

                    case EventType::ORDER:
                        // Broker receives the order and queues it for the next tick
                        broker.on_order(current_event.order); 
                        break;

                    case EventType::FILL:
                        // Ledger updates cash balances and inventory
                        portfolio.on_fill(current_event.fill); 
                        break;
                        
                    case EventType::NONE:
                        break;
                }
            }
        }

        // Stop performance timer
        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed_seconds = end_time - start_time;
        
        // 4. End of Test Analytics
        std::cout << "[SYSTEM] Backtest Complete.\n";
        std::cout << "-----------------------------------------\n";
        portfolio.print_summary();
        std::cout << "-----------------------------------------\n";
        std::cout << "Performance Metrics:\n";
        std::cout << "Ticks Processed : " << ticks_processed << "\n";
        std::cout << "Elapsed Time    : " << std::fixed << std::setprecision(4) << elapsed_seconds.count() << " seconds\n";
        
        if (elapsed_seconds.count() > 0) {
            double tps = ticks_processed / elapsed_seconds.count();
            std::cout << "Throughput      : " << std::fixed << std::setprecision(0) << tps << " ticks/sec\n";
        }
        std::cout << "=========================================\n";

    } catch (const std::exception& e) {
        std::cerr << "[FATAL] Engine Initialization Failed: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}