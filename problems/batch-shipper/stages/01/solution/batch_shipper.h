#pragma once
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "transport.h"

class BatchShipper {
public:
    BatchShipper(Transport& transport, std::size_t max_lines)
        : transport_(transport), max_lines_(max_lines) {
        if (max_lines == 0) throw std::invalid_argument("BatchShipper: max_lines");
    }

    ~BatchShipper() { flush(); }

    BatchShipper(const BatchShipper&) = delete;
    BatchShipper& operator=(const BatchShipper&) = delete;

    void submit(std::string line) {
        const std::lock_guard lock(mutex_);
        lines_.push_back(std::move(line));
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

    Transport& transport_;
    const std::size_t max_lines_;
    std::mutex mutex_;
    std::vector<std::string> lines_;
};
