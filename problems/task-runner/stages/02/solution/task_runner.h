#pragma once
#include <array>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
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

private:
    using Task = std::function<void()>;

    void work();
    bool has_ready() const;
    Task take_ready();

    // The mutex protects everything below, except the threads.
    mutable std::mutex mutex_;
    std::condition_variable work_available_;
    std::condition_variable idle_;
    std::array<std::deque<Task>, 3> ready_;  // one queue per priority
    std::size_t failed_ = 0;
    std::size_t running_ = 0;
    bool stopping_ = false;
    std::vector<std::thread> workers_;
};
