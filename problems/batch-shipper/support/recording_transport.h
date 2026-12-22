// Used by the tests. It remembers what was sent and when.
#pragma once
#include <atomic>
#include <chrono>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "transport.h"

class RecordingTransport : public Transport {
public:
    using Clock = std::chrono::steady_clock;

    explicit RecordingTransport(std::chrono::milliseconds duration = {}) : duration_(duration) {}

    void send(const std::vector<std::string>& lines) override {
        if (busy_.exchange(true)) overlapped_ = true;
        started_ = started_ + 1;
        if (duration_.count() > 0) std::this_thread::sleep_for(duration_);
        const bool fails = failures_ > 0;
        if (fails) {
            failures_ = failures_ - 1;
        } else {
            const std::lock_guard lock(mutex_);
            batches_.push_back(lines);
            times_.push_back(Clock::now());
        }
        busy_ = false;
        if (fails) throw std::runtime_error("connection lost");
    }

    void fail_next(int count) { failures_ = count; }
    bool overlapped() const { return overlapped_; }
    int started() const { return started_; }

    std::vector<std::vector<std::string>> batches() const {
        const std::lock_guard lock(mutex_);
        return batches_;
    }

    std::vector<Clock::time_point> times() const {
        const std::lock_guard lock(mutex_);
        return times_;
    }

    std::vector<std::string> lines() const {
        std::vector<std::string> all;
        for (const auto& batch : batches()) all.insert(all.end(), batch.begin(), batch.end());
        return all;
    }

private:
    const std::chrono::milliseconds duration_;
    std::atomic<bool> busy_{false};
    std::atomic<bool> overlapped_{false};
    std::atomic<int> started_{0};
    std::atomic<int> failures_{0};
    mutable std::mutex mutex_;
    std::vector<std::vector<std::string>> batches_;
    std::vector<Clock::time_point> times_;
};
