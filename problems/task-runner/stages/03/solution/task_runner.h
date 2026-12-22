#pragma once
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

enum class Priority { High, Normal, Low };

class TaskRunner {
public:
    explicit TaskRunner(std::size_t workers);
    ~TaskRunner();

    TaskRunner(const TaskRunner&) = delete;
    TaskRunner& operator=(const TaskRunner&) = delete;

    void post(std::function<void()> task, Priority priority = Priority::Normal);
    void wait_idle();
    std::size_t failed() const;

    using TaskId = std::uint64_t;
    TaskId post_after(std::chrono::milliseconds delay, std::function<void()> task,
                      Priority priority = Priority::Normal);
    bool cancel(TaskId id);

private:
    using Task = std::function<void()>;
    using Clock = std::chrono::steady_clock;
    struct Delayed {
        Task task;
        Priority priority;
    };

    void work();
    bool has_ready() const;
    Task take_ready();
    void collect_due();

    // The mutex protects everything below, except the threads.
    mutable std::mutex mutex_;
    std::condition_variable work_available_;
    std::condition_variable idle_;
    std::array<std::deque<Task>, 3> ready_;  // one queue per priority
    std::size_t failed_ = 0;
    std::map<std::pair<Clock::time_point, TaskId>, Delayed> delayed_;  // soonest first
    std::map<TaskId, Clock::time_point> due_;  // to find a delayed task by its id
    TaskId next_id_ = 1;
    std::size_t running_ = 0;
    bool stopping_ = false;
    std::vector<std::thread> workers_;
};
