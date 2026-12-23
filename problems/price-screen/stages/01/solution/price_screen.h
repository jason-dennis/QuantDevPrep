#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <thread>
#include <type_traits>

namespace detail {

// A value that can be read while it is written. The copy may then be a mix of
// two values, but it is not a data race, because every word is atomic.
template <class T>
class SharedWords {
public:
    // Release: whoever sees one of these words also sees everything before it,
    // above all that the version has already been changed.
    void write(const T& value) {
        std::array<std::uint64_t, kWords> copy{};
        std::memcpy(copy.data(), &value, sizeof(T));
        for (std::size_t i = 0; i < kWords; ++i) words_[i].store(copy[i], std::memory_order_release);
    }

    // Acquire: what the reader does next cannot move in front of these reads.
    void read(T& value) const {
        std::array<std::uint64_t, kWords> copy;
        for (std::size_t i = 0; i < kWords; ++i) copy[i] = words_[i].load(std::memory_order_acquire);
        std::memcpy(&value, copy.data(), sizeof(T));
    }

private:
    static constexpr std::size_t kWords = (sizeof(T) + 7) / 8;
    std::array<std::atomic<std::uint64_t>, kWords> words_{};
};

}  // namespace detail

template <class T>
class LatestValue {
    static_assert(std::is_trivially_copyable_v<T>);

public:
    explicit LatestValue(const T& first) { store(first); }

    // Only one thread calls this. It never waits.
    void store(const T& value) {
        const std::uint64_t state = state_.load(std::memory_order_relaxed);
        state_.store(state + 1, std::memory_order_relaxed);
        words_.write(value);
        state_.store(state + 2, std::memory_order_release);
    }

    // Any number of threads can call this.
    T load() const {
        T value;
        while (true) {
            const std::uint64_t before = state_.load(std::memory_order_acquire);
            if (before % 2 == 0) {
                words_.read(value);
                if (state_.load(std::memory_order_relaxed) == before) return value;
            }
            std::this_thread::yield();
        }
    }

private:
    detail::SharedWords<T> words_;
    // Twice the number of stored values, and one more while the next one is written
    std::atomic<std::uint64_t> state_ = 0;
};
