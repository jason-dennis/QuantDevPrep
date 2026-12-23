#pragma once
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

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

    // The same, but gives up after this time and returns nullopt.
    std::optional<T> pop_for(std::chrono::nanoseconds patience) {
        std::unique_lock lock(mutex_);
        has_dish_.wait_for(lock, patience, [&] { return closed_ || !dishes_.empty(); });
        return take_one();
    }

    // Waits for the first dish and then takes everything that is there, up to
    // `most` dishes. Empty if the restaurant is closed and all dishes are gone.
    std::vector<T> pop_many(std::size_t most) {
        std::vector<T> result;
        if (most == 0) return result;
        std::unique_lock lock(mutex_);
        has_dish_.wait(lock, [&] { return closed_ || !dishes_.empty(); });
        const auto end = dishes_.begin() + static_cast<std::ptrdiff_t>(std::min(most, dishes_.size()));
        result.assign(std::move_iterator(dishes_.begin()), std::move_iterator(end));
        dishes_.erase(dishes_.begin(), end);
        // There is room for several cooks now.
        if (result.size() > 1)
            has_room_.notify_all();
        else
            has_room_.notify_one();
        return result;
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
