#pragma once
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>

class MuseumRoom {
public:
    // Waits until no cleaner is in the room.
    void enter_visitor() { visitor(kForever); }

    // Returns false if the visitor has given up after this time.
    bool enter_visitor_for(std::chrono::nanoseconds patience) { return visitor(end_of(patience)); }

    void leave_visitor() {
        const std::lock_guard lock(mutex_);
        if (--visitors_ == 0) cleaner_may_enter_.notify_one();
    }

    // Waits until the room is empty.
    void enter_cleaner() { cleaner(kForever); }

    // Returns false if the cleaner has given up after this time.
    bool enter_cleaner_for(std::chrono::nanoseconds patience) { return cleaner(end_of(patience)); }

    void leave_cleaner() {
        const std::lock_guard lock(mutex_);
        cleaner_ = false;
        if (waiting_visitors_ > 0)
            let_visitors_in();
        else
            cleaner_may_enter_.notify_one();
    }

private:
    using Clock = std::chrono::steady_clock;
    static constexpr Clock::time_point kForever = Clock::time_point::max();

    static Clock::time_point end_of(std::chrono::nanoseconds patience) {
        const Clock::time_point now = Clock::now();
        // A very long time must not overflow.
        return patience >= kForever - now ? kForever : now + std::chrono::duration_cast<Clock::duration>(patience);
    }

    template <class Condition>
    static bool wait(std::condition_variable& variable, std::unique_lock<std::mutex>& lock, Clock::time_point end,
                     Condition condition) {
        if (end != kForever) return variable.wait_until(lock, end, condition);
        variable.wait(lock, condition);
        return true;
    }

    bool visitor(Clock::time_point end) {
        std::unique_lock lock(mutex_);
        if (!cleaner_ && waiting_cleaners_ == 0) {
            ++visitors_;
            return true;
        }
        // The next cleaner that leaves lets this whole group in.
        const std::uint64_t group = group_;
        ++waiting_visitors_;
        if (wait(visitors_may_enter_, lock, end, [&] { return group_ != group; })) return true;
        --waiting_visitors_;
        return false;
    }

    bool cleaner(Clock::time_point end) {
        std::unique_lock lock(mutex_);
        ++waiting_cleaners_;
        const bool entered = wait(cleaner_may_enter_, lock, end, [&] { return !cleaner_ && visitors_ == 0; });
        --waiting_cleaners_;
        if (entered) {
            cleaner_ = true;
        } else if (!cleaner_) {
            // This cleaner may have been the only reason why visitors are waiting,
            // and it may have been woken up in place of another cleaner.
            if (waiting_cleaners_ == 0)
                let_visitors_in();
            else if (visitors_ == 0)
                cleaner_may_enter_.notify_one();
        }
        return entered;
    }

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
