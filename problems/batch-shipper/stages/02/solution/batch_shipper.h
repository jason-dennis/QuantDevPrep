#pragma once
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "transport.h"

class BatchShipper {
public:
    BatchShipper(Transport& transport, std::size_t max_lines, std::chrono::milliseconds max_age)
        : transport_(transport), max_lines_(max_lines), max_age_(max_age) {
        if (max_lines == 0) throw std::invalid_argument("BatchShipper: max_lines");
        timer_ = std::thread([this] { send_old_lines(); });
    }

    ~BatchShipper() {
        {
            const std::lock_guard lock(mutex_);
            stop_ = true;
        }
        changed_.notify_one();
        timer_.join();
        flush();
    }

    BatchShipper(const BatchShipper&) = delete;
    BatchShipper& operator=(const BatchShipper&) = delete;

    void submit(std::string line) {
        const std::lock_guard lock(mutex_);
        lines_.push_back(std::move(line));
        if (lines_.size() == 1) {
            deadline_ = std::chrono::steady_clock::now() + max_age_;
            changed_.notify_one();
        }
        if (lines_.size() >= max_lines_) send_all();
    }

    void flush() {
        const std::lock_guard lock(mutex_);
        send_all();
    }

private:
    // Call this with the lock. That is why there is never more than one send,
    // and why nobody can add a line in the meantime.
    void send_all() {
        if (lines_.empty()) return;
        std::vector<std::string> batch;
        batch.swap(lines_);
        transport_.send(batch);
    }

    void send_old_lines() {
        std::unique_lock lock(mutex_);
        while (!stop_) {
            if (lines_.empty()) {
                changed_.wait(lock);
            } else if (std::chrono::steady_clock::now() >= deadline_) {
                send_all();
            } else {
                // A copy, because another thread can change deadline_ while we wait.
                const auto deadline = deadline_;
                changed_.wait_until(lock, deadline);
            }
        }
    }

    Transport& transport_;
    const std::size_t max_lines_;
    const std::chrono::milliseconds max_age_;
    std::mutex mutex_;
    std::vector<std::string> lines_;
    std::chrono::steady_clock::time_point deadline_;  // of the oldest line
    std::condition_variable changed_;
    bool stop_ = false;
    std::thread timer_;
};
