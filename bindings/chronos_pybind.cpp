#include <pybind11/pybind11.h>
#include <pybind11/stl.h> 
#include <vector>
#include <string>

#include "../include/types.h"
#include "../include/ring_buffer.h"
#include "../include/mmap_reader.h"
#include "../include/execution.h"
#include "../include/portfolio.h"

namespace py = pybind11;

// The missing base class for the Python bindings
class Strategy {
public:
    virtual ~Strategy() = default;
    virtual void on_tick(const TickEvent& tick, EventBus<65536>& bus) = 0;
};

// A simplified wrapper to run the engine and return the ledger to Python
std::vector<FillEvent> run_backtest(const std::string& data_path, double starting_capital, double commission_rate) {
    EventBus<65536> event_bus; 
    MmapReader tick_stream(data_path);
    
    class TestStrategy : public Strategy {
        bool in_position = false;
    public:
        void on_tick(const TickEvent& tick, EventBus<65536>& bus) override {
            if (!in_position && tick.ask < 150.00) {
                // Explicit initialization to satisfy GCC 15 union rules
                Event e;
                e.type = EventType::SIGNAL;
                e.signal = {tick.timestamp_ns, tick.ticker_id, 1};
                bus.push(e);
                in_position = true;
            } else if (in_position && tick.bid > 155.00) {
                Event e;
                e.type = EventType::SIGNAL;
                e.signal = {tick.timestamp_ns, tick.ticker_id, -1};
                bus.push(e);
                in_position = false;
            }
        }
    };

    TestStrategy strategy;
    ExecutionHandler broker(commission_rate);
    PortfolioManager portfolio(starting_capital);
    
    std::vector<FillEvent> execution_ledger;
    execution_ledger.reserve(10000); 

    TickEvent current_tick;
    Event current_event;

    // --- THE HOT LOOP ---
    while (tick_stream.read_next(current_tick)) {
        Event t_event;
        t_event.type = EventType::TICK;
        t_event.tick = current_tick;
        event_bus.push(t_event);

        while (event_bus.pop(current_event)) {
            switch (current_event.type) {
                case EventType::TICK:
                    strategy.on_tick(current_event.tick, event_bus);
                    broker.on_tick(current_event.tick, event_bus); 
                    break;
                case EventType::SIGNAL: {
                    Event o_event;
                    o_event.type = EventType::ORDER;
                    o_event.order = {current_event.signal.timestamp_ns, current_event.signal.ticker_id, current_event.signal.direction, 100};
                    event_bus.push(o_event);
                    break;
                }
                case EventType::ORDER:
                    broker.on_order(current_event.order); 
                    break;
                case EventType::FILL:
                    portfolio.on_fill(current_event.fill);
                    execution_ledger.push_back(current_event.fill); 
                    break;
                case EventType::NONE: break;
            }
        }
    }
    // --- END HOT LOOP ---

    return execution_ledger;
}

// Bindings Definition
PYBIND11_MODULE(chronos_core, m) {
    m.doc() = "Chronos High-Frequency Backtesting Core";

    py::class_<FillEvent>(m, "FillEvent")
        .def_readonly("timestamp_ns", &FillEvent::timestamp_ns)
        .def_readonly("ticker_id", &FillEvent::ticker_id)
        .def_readonly("execution_price", &FillEvent::execution_price)
        .def_readonly("quantity", &FillEvent::quantity)
        .def_readonly("commission_paid", &FillEvent::commission_paid);

    m.def("run_backtest", &run_backtest, "Run the C++ deterministic engine",
          py::arg("data_path"), 
          py::arg("starting_capital") = 100000.0, 
          py::arg("commission_rate") = 0.0001);
}