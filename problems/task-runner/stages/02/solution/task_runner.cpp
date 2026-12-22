#include "task_runner.h"

#include <stdexcept>
#include <utility>

namespace {
std::size_t index_of(Priority p) { return static_cast<std::size_t>(p); }
}  // namespace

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

void TaskRunner::post(std::function<void()> task, Priority priority) {
    {
        const std::lock_guard lock(mutex_);
        ready_[index_of(priority)].push_back(std::move(task));
    }
    work_available_.notify_one();
}

void TaskRunner::wait_idle() {
    std::unique_lock lock(mutex_);
    idle_.wait(lock, [this] { return !has_ready() && running_ == 0; });
}

std::size_t TaskRunner::failed() const {
    const std::lock_guard lock(mutex_);
    return failed_;
}

bool TaskRunner::has_ready() const {
    for (const auto& queue : ready_)
        if (!queue.empty()) return true;
    return false;
}

TaskRunner::Task TaskRunner::take_ready() {
    for (auto& queue : ready_) {
        if (queue.empty()) continue;
        Task task = std::move(queue.front());
        queue.pop_front();
        return task;
    }
    return nullptr;
}

void TaskRunner::work() {
    std::unique_lock lock(mutex_);
    while (true) {
        work_available_.wait(lock, [this] { return stopping_ || has_ready(); });
        if (!has_ready()) return;  // stopping, and nothing is left
        Task task = take_ready();
        ++running_;
        lock.unlock();
        bool ok = true;
        try {
            task();
        } catch (...) {
            ok = false;
        }
        task = nullptr;  // destroy what the task owns before we report idle
        lock.lock();
        --running_;
        if (!ok) ++failed_;
        if (!has_ready() && running_ == 0) idle_.notify_all();
    }
}
