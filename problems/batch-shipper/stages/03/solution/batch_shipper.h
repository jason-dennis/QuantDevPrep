#pragma once
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "transport.h"

class BatchShipper {
    using Clock = std::chrono::steady_clock;

public:
    BatchShipper(Transport& transport, std::size_t max_lines, std::chrono::milliseconds max_age,
                 std::size_t max_held)
        : transport_(transport), max_lines_(max_lines), max_age_(max_age), max_held_(max_held) {
        if (max_lines == 0) throw std::invalid_argument("BatchShipper: max_lines");
        if (max_held < max_lines) throw std::invalid_argument("BatchShipper: max_held");
        sender_ = std::thread([this] { run(); });
    }

    BatchShipper(Transport& transport, std::size_t max_lines, std::chrono::milliseconds max_age)
        : BatchShipper(transport, max_lines, max_age, max_lines) {}

    ~BatchShipper() {
        {
            const std::lock_guard lock(mutex_);
            stop_ = true;
        }
        work_.notify_one();
        sender_.join();
    }

    BatchShipper(const BatchShipper&) = delete;
    BatchShipper& operator=(const BatchShipper&) = delete;

    void submit(std::string line) {
        std::unique_lock lock(mutex_);
        done_.wait(lock, [&] { return has_room(); });
        add(std::move(line));
    }

    bool try_submit(std::string line) {
        const std::lock_guard lock(mutex_);
        if (!has_room()) return false;
        add(std::move(line));
        return true;
    }

    void flush() {
        std::unique_lock lock(mutex_);
        const std::uint64_t target = submitted_;
        flush_until_ = std::max(flush_until_, target);
        work_.notify_one();
        done_.wait(lock, [&] { return finished_ >= target; });
    }

    std::size_t lost() const {
        const std::lock_guard lock(mutex_);
        return lost_;
    }

private:
    struct Entry {
        std::string line;
        Clock::time_point deadline;
    };

    bool has_room() const { return submitted_ - finished_ < max_held_; }

    void add(std::string line) {
        waiting_.push_back({std::move(line), Clock::now() + max_age_});
        ++submitted_;
        // The sender has to know about a new deadline and about a full batch.
        if (waiting_.size() == 1 || waiting_.size() == max_lines_) work_.notify_one();
    }

    bool must_send() const {
        return !waiting_.empty() &&
               (stop_ || waiting_.size() >= max_lines_ || finished_ < flush_until_ ||
                Clock::now() >= waiting_.front().deadline);
    }

    void run() {
        std::unique_lock lock(mutex_);
        while (true) {
            if (must_send()) {
                send_batch(lock);
            } else if (!waiting_.empty()) {
                const Clock::time_point deadline = waiting_.front().deadline;
                work_.wait_until(lock, deadline);
            } else if (stop_) {
                return;
            } else {
                work_.wait(lock);
            }
        }
    }

    void send_batch(std::unique_lock<std::mutex>& lock) {
        std::vector<std::string> batch;
        while (!waiting_.empty() && batch.size() < max_lines_) {
            batch.push_back(std::move(waiting_.front().line));
            waiting_.pop_front();
        }
        lock.unlock();
        bool success = true;
        try {
            transport_.send(batch);
        } catch (...) {
            success = false;
        }
        lock.lock();
        finished_ += batch.size();
        if (!success) lost_ += batch.size();
        done_.notify_all();
    }

    Transport& transport_;
    const std::size_t max_lines_;
    const std::chrono::milliseconds max_age_;
    const std::size_t max_held_;

    mutable std::mutex mutex_;
    std::condition_variable work_;  // for the sender
    std::condition_variable done_;  // for everybody who waits for the sender
    std::deque<Entry> waiting_;
    std::uint64_t submitted_ = 0;
    std::uint64_t finished_ = 0;  // sent or lost
    std::uint64_t flush_until_ = 0;
    std::size_t lost_ = 0;
    bool stop_ = false;
    std::thread sender_;  // only this thread uses the transport
};
