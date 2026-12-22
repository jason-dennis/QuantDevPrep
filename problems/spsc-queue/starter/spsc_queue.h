#pragma once
#include <cstddef>
#include <optional>

template <class T>
class SpscQueue {
public:
    // Room for exactly `capacity` elements.
    explicit SpscQueue(std::size_t capacity) { (void)capacity; }

    SpscQueue(const SpscQueue&) = delete;
    SpscQueue& operator=(const SpscQueue&) = delete;

    // Producer thread: adds an element. Returns false if the queue is full, and then
    // the value has not been touched.
    bool try_push(T&& value) {
        (void)value;
        return false;
    }

    // Consumer thread: removes the oldest element. nullopt if the queue is empty.
    std::optional<T> try_pop() { return std::nullopt; }

    // The number that was given to the constructor.
    std::size_t capacity() const { return 0; }
};
