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
        read(value);
        return value;
    }

    // Returns false if nothing was stored since this version. Otherwise, it
    // changes both. Version 0 is older than every value.
    bool load_if_new(std::uint64_t& version, T& value) const {
        // While a value is being written, the one before it still counts.
        if (state_.load(std::memory_order_acquire) / 2 == version) return false;
        version = read(value);
        return true;
    }

private:
    // Returns the number of the value.
    std::uint64_t read(T& value) const {
        while (true) {
            const std::uint64_t before = state_.load(std::memory_order_acquire);
            if (before % 2 == 0) {
                T copy;
                words_.read(copy);
                if (state_.load(std::memory_order_relaxed) == before) {
                    value = copy;
                    return before / 2;
                }
            }
            std::this_thread::yield();
        }
    }

    detail::SharedWords<T> words_;
    // Twice the number of stored values, and one more while the next one is written
    std::atomic<std::uint64_t> state_ = 0;
};

// Keeps the last N messages.
template <class T, std::size_t N>
class Broadcast {
    static_assert(std::is_trivially_copyable_v<T> && N >= 1);

public:
    // Only one thread calls this. It never waits.
    void publish(const T& message) {
        const std::uint64_t number = count_.load(std::memory_order_relaxed);
        Slot& slot = slots_[number % N];
        slot.state.store(2 * number + 1, std::memory_order_relaxed);
        slot.words.write(message);
        slot.state.store(2 * number + 2, std::memory_order_release);
        count_.store(number + 1, std::memory_order_release);
    }

    // Belongs to one thread.
    class Reader {
    public:
        // Begins with the next message that is published.
        explicit Reader(const Broadcast& source)
            : source_(&source), next_(source.count_.load(std::memory_order_acquire)) {}

        // The next message, or false if there is none yet
        bool read(T& message) {
            while (true) {
                const Slot& slot = source_->slots_[next_ % N];
                const std::uint64_t ready = 2 * next_ + 2;
                const std::uint64_t before = slot.state.load(std::memory_order_acquire);
                if (before < ready) return false;
                if (before == ready) {
                    T copy;
                    slot.words.read(copy);
                    if (slot.state.load(std::memory_order_relaxed) == ready) {
                        message = copy;
                        ++next_;
                        return true;
                    }
                }
                // The writer has overtaken us. Continue with the oldest message that is left.
                const std::uint64_t count = source_->count_.load(std::memory_order_acquire);
                std::uint64_t oldest = count > N ? count - N : 0;
                // It is being replaced at this very moment.
                if (oldest <= next_) oldest = next_ + 1;
                lost_ += oldest - next_;
                next_ = oldest;
            }
        }

        // How many messages this reader has missed
        std::uint64_t lost() const { return lost_; }

    private:
        const Broadcast* source_;
        std::uint64_t next_;
        std::uint64_t lost_ = 0;
    };

private:
    struct alignas(64) Slot {
        // 2 n + 1 while message n is written, and 2 n + 2 when it is complete
        std::atomic<std::uint64_t> state = 0;
        detail::SharedWords<T> words;
    };

    std::array<Slot, N> slots_;
    alignas(64) std::atomic<std::uint64_t> count_ = 0;
};
