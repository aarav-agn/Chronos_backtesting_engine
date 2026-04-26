#pragma once
#include <cstdint>

enum class EventType : uint8_t { TICK, SIGNAL, ORDER, FILL, NONE };

// 1. The Raw Data
struct TickEvent {
    int64_t timestamp_ns;
    uint32_t ticker_id;
    double bid;
    double ask;
    uint32_t bid_size;
    uint32_t ask_size;
};

// 2. The Trading Logic Output
struct SignalEvent {
    int64_t timestamp_ns;
    uint32_t ticker_id;
    int8_t direction; // 1 for LONG, -1 for SHORT, 0 for EXIT
};

// 3. The Broker Order
struct OrderEvent {
    int64_t timestamp_ns;
    uint32_t ticker_id;
    int8_t direction;
    uint32_t quantity;
};

// 4. The Final Execution Record
struct FillEvent {
    int64_t timestamp_ns;
    uint32_t ticker_id;
    double execution_price;
    uint32_t quantity;
    double commission_paid;
};

// Zero-allocation Event wrapper
struct Event {
    EventType type = EventType::NONE;
    union {
        TickEvent tick;
        SignalEvent signal;
        OrderEvent order;
        FillEvent fill;
    };
    
    Event() {} // Default constructor required for the union
};