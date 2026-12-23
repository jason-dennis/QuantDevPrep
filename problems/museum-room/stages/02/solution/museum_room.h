#pragma once
#include <condition_variable>
#include <cstdint>
#include <mutex>

class MuseumRoom {
public:
    // Waits until no cleaner is in the room.
    void enter_visitor() {
        std::unique_lock lock(mutex_);
        if (!cleaner_ && waiting_cleaners_ == 0) {
            ++visitors_;
            return;
        }
        // The next cleaner that leaves lets this whole group in.
        const std::uint64_t group = group_;
        ++waiting_visitors_;
        visitors_may_enter_.wait(lock, [&] { return group_ != group; });
    }

    void leave_visitor() {
        const std::lock_guard lock(mutex_);
        if (--visitors_ == 0) cleaner_may_enter_.notify_one();
    }

    // Waits until the room is empty.
    void enter_cleaner() {
        std::unique_lock lock(mutex_);
        ++waiting_cleaners_;
        cleaner_may_enter_.wait(lock, [&] { return !cleaner_ && visitors_ == 0; });
        --waiting_cleaners_;
        cleaner_ = true;
    }

    void leave_cleaner() {
        const std::lock_guard lock(mutex_);
        cleaner_ = false;
        if (waiting_visitors_ > 0)
            let_visitors_in();
        else
            cleaner_may_enter_.notify_one();
    }

private:
    // All waiting visitors are inside from this moment on, even if their threads
    // have not noticed it yet. So no cleaner can be faster.
    void let_visitors_in() {
        visitors_ += waiting_visitors_;
        waiting_visitors_ = 0;
        ++group_;
        visitors_may_enter_.notify_all();
    }

    std::mutex mutex_;
    std::condition_variable visitors_may_enter_;
    std::condition_variable cleaner_may_enter_;
    int visitors_ = 0;  // inside
    int waiting_visitors_ = 0;
    int waiting_cleaners_ = 0;
    std::uint64_t group_ = 0;  // goes up whenever waiting visitors are let in
    bool cleaner_ = false;
};
