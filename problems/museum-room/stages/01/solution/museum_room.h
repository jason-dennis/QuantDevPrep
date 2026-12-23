#pragma once
#include <condition_variable>
#include <mutex>

class MuseumRoom {
public:
    // Waits until no cleaner is in the room.
    void enter_visitor() {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [&] { return !cleaner_; });
        ++visitors_;
    }

    void leave_visitor() {
        const std::lock_guard lock(mutex_);
        if (--visitors_ == 0) changed_.notify_all();
    }

    // Waits until the room is empty.
    void enter_cleaner() {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [&] { return !cleaner_ && visitors_ == 0; });
        cleaner_ = true;
    }

    void leave_cleaner() {
        const std::lock_guard lock(mutex_);
        cleaner_ = false;
        changed_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    int visitors_ = 0;
    bool cleaner_ = false;
};
