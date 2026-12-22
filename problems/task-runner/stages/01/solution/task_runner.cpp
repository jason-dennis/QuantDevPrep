#include "task_runner.h"

#include <stdexcept>
#include <utility>

TaskRunner::TaskRunner(std::size_t workers) {
    if (workers == 0) throw std::invalid_argument("TaskRunner: no workers");
    for (std::size_t i = 0; i < workers; ++i) workers_.emplace_back([this] { work(); });
}

TaskRunner::~TaskRunner() {
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    work_available_.notify_all();
    for (std::thread& worker : workers_) worker.join();
}

void TaskRunner::post(std::function<void()> task) {
    {
        const std::lock_guard lock(mutex_);
        ready_.push_back(std::move(task));
    }
    work_available_.notify_one();
}

void TaskRunner::wait_idle() {
    std::unique_lock lock(mutex_);
    idle_.wait(lock, [this] { return ready_.empty() && running_ == 0; });
}

void TaskRunner::work() {
    std::unique_lock lock(mutex_);
    while (true) {
        work_available_.wait(lock, [this] { return stopping_ || !ready_.empty(); });
        if (ready_.empty()) return;  // stopping, and nothing is left
        Task task = std::move(ready_.front());
        ready_.pop_front();
        ++running_;
        lock.unlock();
        task();
        task = nullptr;  // destroy what the task owns before we report idle
        lock.lock();
        --running_;
        if (ready_.empty() && running_ == 0) idle_.notify_all();
    }
}
