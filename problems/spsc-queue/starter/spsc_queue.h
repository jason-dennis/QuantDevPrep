#pragma once
#include <cstddef>
#include <optional>

template <class T>
class SpscQueue {
public:
    explicit SpscQueue(std::size_t capacity) { (void)capacity; }

    SpscQueue(const SpscQueue&) = delete;
    SpscQueue& operator=(const SpscQueue&) = delete;

    // Producer thread
    bool try_push(T&& value) {
        (void)value;
        return false;
    }

    // Consumer thread
    std::optional<T> try_pop() { return std::nullopt; }

    std::size_t capacity() const { return 0; }
};
