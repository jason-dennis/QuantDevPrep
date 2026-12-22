#pragma once
#include <cstddef>
#include <functional>

class TaskRunner {
public:
    explicit TaskRunner(std::size_t workers);
    ~TaskRunner();

    TaskRunner(const TaskRunner&) = delete;
    TaskRunner& operator=(const TaskRunner&) = delete;

    void post(std::function<void()> task);
    void wait_idle();
};
