#pragma once
#include <atomic>
#include <mutex>
#include <optional>
#include <utility>

template <class T, class Create>
class LazyValue {
public:
    // create() returns the value. It is called when the value is needed for the first time.
    explicit LazyValue(Create create) : create_(std::move(create)) {}

    LazyValue(const LazyValue&) = delete;
    LazyValue& operator=(const LazyValue&) = delete;

    T& get() {
        // Fast way: whoever sees the address also sees the complete value.
        if (T* value = ready_.load(std::memory_order_acquire)) return *value;
        const std::lock_guard lock(mutex_);
        // Another thread may have created it while we were waiting.
        if (!value_) {
            value_.emplace(create_());
            ready_.store(&*value_, std::memory_order_release);
        }
        return *value_;
    }

    bool is_created() const { return ready_.load(std::memory_order_acquire) != nullptr; }

private:
    Create create_;
    std::mutex mutex_;
    std::optional<T> value_;
    std::atomic<T*> ready_ = nullptr;  // the address of the complete value
};
