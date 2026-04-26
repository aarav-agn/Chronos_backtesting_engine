#pragma once
#include <array>
#include <atomic>
#include <optional>
#include "types.h"

template<size_t Size>
class EventBus {
private:
    std::array<Event, Size> buffer;
    alignas(64) std::atomic<size_t> head{0}; // Align to cache line to prevent false sharing
    alignas(64) std::atomic<size_t> tail{0};

public:
    // O(1) Push
    bool push(const Event& event) {
        size_t current_tail = tail.load(std::memory_order_relaxed);
        size_t next_tail = (current_tail + 1) % Size;

        if (next_tail == head.load(std::memory_order_acquire)) {
            return false; // Buffer is full
        }

        buffer[current_tail] = event;
        tail.store(next_tail, std::memory_order_release);
        return true;
    }

    // O(1) Pop
    bool pop(Event& event) {
        size_t current_head = head.load(std::memory_order_relaxed);

        if (current_head == tail.load(std::memory_order_acquire)) {
            return false; // Buffer is empty
        }

        event = buffer[current_head];
        head.store((current_head + 1) % Size, std::memory_order_release);
        return true;
    }
    
    bool has_events() const {
        return head.load(std::memory_order_acquire) != tail.load(std::memory_order_acquire);
    }
};