#pragma once
#include <algorithm>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

template <class T>
class SpscQueue {
public:
    explicit SpscQueue(std::size_t capacity)
        : capacity_(capacity), mask_(std::bit_ceil(capacity) - 1) {
        if (capacity == 0) throw std::invalid_argument("SpscQueue: capacity");
        slots_.resize(mask_ + 1);
    }

    SpscQueue(const SpscQueue&) = delete;
    SpscQueue& operator=(const SpscQueue&) = delete;

    // Producer thread
    bool try_push(T&& value) {
        T* slot = claim();
        if (!slot) return false;
        *slot = std::move(value);
        publish();
        return true;
    }

    std::size_t push_some(std::span<T> values) {
        const std::uint64_t tail = tail_.load(std::memory_order_relaxed);
        const std::size_t count = std::min(values.size(), free_slots(tail, values.size()));
        for (std::size_t i = 0; i < count; ++i) slots_[(tail + i) & mask_] = std::move(values[i]);
        if (count > 0) tail_.store(tail + count, std::memory_order_release);
        return count;
    }

    T* claim() {
        const std::uint64_t tail = tail_.load(std::memory_order_relaxed);
        return free_slots(tail, 1) == 0 ? nullptr : &slots_[tail & mask_];
    }

    void publish() {
        // release: whoever sees the new tail also sees the value.
        tail_.store(tail_.load(std::memory_order_relaxed) + 1, std::memory_order_release);
    }

    // Consumer thread
    std::optional<T> try_pop() {
        T* slot = front();
        if (!slot) return std::nullopt;
        std::optional<T> value(std::move(*slot));
        pop();
        return value;
    }

    std::size_t pop_some(std::span<T> out) {
        const std::uint64_t head = head_.load(std::memory_order_relaxed);
        const std::size_t count = std::min(out.size(), filled_slots(head, out.size()));
        for (std::size_t i = 0; i < count; ++i) out[i] = std::move(slots_[(head + i) & mask_]);
        if (count > 0) head_.store(head + count, std::memory_order_release);
        return count;
    }

    T* front() {
        const std::uint64_t head = head_.load(std::memory_order_relaxed);
        return filled_slots(head, 1) == 0 ? nullptr : &slots_[head & mask_];
    }

    void pop() {
        // release: the producer may write here again only after we have read.
        head_.store(head_.load(std::memory_order_relaxed) + 1, std::memory_order_release);
    }

    std::size_t capacity() const { return capacity_; }

private:
    // Both functions look at the other thread's counter only if the last known
    // value is not enough. That saves most of the traffic between the cores.
    std::size_t free_slots(std::uint64_t tail, std::size_t wanted) {
        if (capacity_ - (tail - known_head_) < wanted)
            known_head_ = head_.load(std::memory_order_acquire);
        return capacity_ - static_cast<std::size_t>(tail - known_head_);
    }

    std::size_t filled_slots(std::uint64_t head, std::size_t wanted) {
        if (known_tail_ - head < wanted) known_tail_ = tail_.load(std::memory_order_acquire);
        return static_cast<std::size_t>(known_tail_ - head);
    }

    static constexpr std::size_t kCacheLine = 128;  // Apple processors use 128 bytes

    std::vector<T> slots_;
    const std::size_t capacity_;
    const std::uint64_t mask_;  // the number of slots is a power of two

    // The counters only grow. Each thread writes to its own cache line.
    alignas(kCacheLine) std::atomic<std::uint64_t> tail_{0};  // written by the producer
    std::uint64_t known_head_ = 0;                            // producer only
    alignas(kCacheLine) std::atomic<std::uint64_t> head_{0};  // written by the consumer
    std::uint64_t known_tail_ = 0;                            // consumer only
};
