#pragma once
#include <cstddef>
#include <functional>

class TaskRunner {
public:
    // workers: how many threads run the tasks.
    explicit TaskRunner(std::size_t workers);
    // Runs all tasks that are left, then ends the threads.
    ~TaskRunner();

    TaskRunner(const TaskRunner&) = delete;
    TaskRunner& operator=(const TaskRunner&) = delete;

    // Returns immediately. A worker runs the task later.
    void post(std::function<void()> task);
    // Blocks until no task is waiting and none is running.
    void wait_idle();
};
