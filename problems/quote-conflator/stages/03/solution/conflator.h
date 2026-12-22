#pragma once
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <unordered_map>

using SymbolId = std::uint32_t;

struct Quote {
    std::int64_t bid;
    std::int64_t ask;

    friend bool operator==(const Quote&, const Quote&) = default;
};

struct TradeSummary {
    std::int64_t volume;
    std::int64_t last;
    std::int64_t high;
    std::int64_t low;

    friend bool operator==(const TradeSummary&, const TradeSummary&) = default;
};

struct Update {
    SymbolId symbol;
    std::optional<Quote> quote;
    std::optional<TradeSummary> trades;
};

class Conflator {
public:
    void publish(SymbolId symbol, const Quote& quote) {
        {
            const std::lock_guard lock(mutex_);
            if (closed_) return;
            update_for(symbol).quote = quote;
        }
        ready_.notify_one();
    }

    void publish_trade(SymbolId symbol, std::int64_t price, std::int64_t quantity) {
        {
            const std::lock_guard lock(mutex_);
            if (closed_) return;
            add_trade(update_for(symbol).trades, price, quantity);
        }
        ready_.notify_one();
    }

    std::optional<Update> poll() {
        const std::lock_guard lock(mutex_);
        return take_first();
    }

    std::optional<Update> wait(std::chrono::milliseconds timeout) {
        std::unique_lock lock(mutex_);
        ready_.wait_for(lock, timeout, [this] { return closed_ || !order_.empty(); });
        return take_first();
    }

    void close() {
        {
            const std::lock_guard lock(mutex_);
            closed_ = true;
        }
        ready_.notify_all();
    }

    std::size_t pending() const {
        const std::lock_guard lock(mutex_);
        return order_.size();
    }

private:
    // These functions expect the caller to hold the mutex.

    // The update that is waiting for this symbol, or a new one at the end.
    Update& update_for(SymbolId symbol) {
        const auto [it, is_new] = waiting_.try_emplace(symbol, Update{symbol, {}, {}});
        if (is_new) order_.push_back(symbol);
        return it->second;
    }

    static void add_trade(std::optional<TradeSummary>& sum, std::int64_t price,
                          std::int64_t quantity) {
        if (!sum) {
            sum = TradeSummary{quantity, price, price, price};
            return;
        }
        sum->volume += quantity;
        sum->last = price;
        sum->high = std::max(sum->high, price);
        sum->low = std::min(sum->low, price);
    }

    std::optional<Update> take_first() {
        if (order_.empty()) return std::nullopt;
        const auto it = waiting_.find(order_.front());
        order_.pop_front();
        const Update update = it->second;
        waiting_.erase(it);
        return update;
    }

    std::unordered_map<SymbolId, Update> waiting_;
    std::deque<SymbolId> order_;  // every waiting symbol once
    bool closed_ = false;
    mutable std::mutex mutex_;
    std::condition_variable ready_;
};
