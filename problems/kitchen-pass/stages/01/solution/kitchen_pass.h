#pragma once
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <utility>

template <class T>
class KitchenPass {
public:
    // There is room for this number of dishes. At least 1.
    explicit KitchenPass(std::size_t capacity) : capacity_(capacity) {}

    // Waits until there is room.
    void push(T dish) {
        std::unique_lock lock(mutex_);
        has_room_.wait(lock, [&] { return dishes_.size() < capacity_; });
        dishes_.push_back(std::move(dish));
        has_dish_.notify_one();
    }

    // Waits until there is a dish. The oldest one comes first.
    T pop() {
        std::unique_lock lock(mutex_);
        has_dish_.wait(lock, [&] { return !dishes_.empty(); });
        T dish = std::move(dishes_.front());
        dishes_.pop_front();
        has_room_.notify_one();
        return dish;
    }

    std::size_t size() const {
        const std::lock_guard lock(mutex_);
        return dishes_.size();
    }

private:
    const std::size_t capacity_;
    mutable std::mutex mutex_;
    std::condition_variable has_room_;
    std::condition_variable has_dish_;
    std::deque<T> dishes_;
};
