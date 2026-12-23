#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>

template <class T, class Create>
class LazyValue {
public:
    // create() returns the value. It is called when the value is needed for the first time.
    explicit LazyValue(Create create) : create_(std::move(create)) {}

    LazyValue(const LazyValue&) = delete;
    LazyValue& operator=(const LazyValue&) = delete;

    // Keeps this value alive, also after reset().
    std::shared_ptr<T> get() {
        {
            const std::lock_guard lock(mutex_);
            if (value_) return value_;
        }
        // Only one thread creates, and the others wait here. reset() and is_created() do not.
        const std::lock_guard creating(creating_);
        std::uint64_t round;
        {
            const std::lock_guard lock(mutex_);
            if (value_) return value_;
            round = round_;
        }
        auto value = std::make_shared<T>(create_());
        const std::lock_guard lock(mutex_);
        // After a reset, this value is already old. This caller still gets it, but nobody else.
        if (round == round_) value_ = value;
        return value;
    }

    bool is_created() const {
        const std::lock_guard lock(mutex_);
        return value_ != nullptr;
    }

    // The next get() creates a new value.
    void reset() {
        std::shared_ptr<T> old;  // is destroyed without the lock
        const std::lock_guard lock(mutex_);
        old = std::move(value_);
        ++round_;
    }

private:
    Create create_;
    std::mutex creating_;
    mutable std::mutex mutex_;  // for the members below, and only for a moment
    std::shared_ptr<T> value_;
    std::uint64_t round_ = 0;  // goes up with every reset
};
