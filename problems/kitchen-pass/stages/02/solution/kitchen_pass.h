#pragma once
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

template <class T>
class KitchenPass {
public:
    // There is room for this number of dishes. At least 1.
    explicit KitchenPass(std::size_t capacity) : capacity_(capacity) {}

    // Waits until there is room. Returns false if the restaurant is closed.
    bool push(T dish) {
        std::unique_lock lock(mutex_);
        has_room_.wait(lock, [&] { return closed_ || dishes_.size() < capacity_; });
        if (closed_) return false;
        dishes_.push_back(std::move(dish));
        has_dish_.notify_one();
        return true;
    }

    // Waits until there is a dish. The oldest one comes first. Returns nullopt
    // if the restaurant is closed and all dishes are gone.
    std::optional<T> pop() {
        std::unique_lock lock(mutex_);
        has_dish_.wait(lock, [&] { return closed_ || !dishes_.empty(); });
        return take_one();
    }

    void close() {
        const std::lock_guard lock(mutex_);
        closed_ = true;
        has_room_.notify_all();
        has_dish_.notify_all();
    }

    std::size_t size() const {
        const std::lock_guard lock(mutex_);
        return dishes_.size();
    }

private:
    // The mutex is locked.
    std::optional<T> take_one() {
        if (dishes_.empty()) return std::nullopt;
        std::optional<T> dish = std::move(dishes_.front());
        dishes_.pop_front();
        has_room_.notify_one();
        return dish;
    }

    const std::size_t capacity_;
    mutable std::mutex mutex_;
    std::condition_variable has_room_;
    std::condition_variable has_dish_;
    std::deque<T> dishes_;
    bool closed_ = false;
};
