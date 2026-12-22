#include "task_runner.h"

#include <stdexcept>

namespace {
std::size_t index_of(Priority p) { return static_cast<std::size_t>(p); }
}  // namespace

TaskRunner::TaskRunner(std::size_t workers) {
    if (workers == 0) throw std::invalid_argument("TaskRunner: no workers");
    for (std::size_t i = 0; i < workers; ++i) workers_.emplace_back([this] { work(); });
}

TaskRunner::~TaskRunner() {
    decltype(delayed_) dropped;  // destroyed after the mutex is released
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
        collect_due();
        dropped.swap(delayed_);
        due_.clear();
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
    idle_.wait(lock, [this] {
        collect_due();
        return !has_ready() && running_ == 0;
    });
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

TaskRunner::TaskId TaskRunner::post_after(std::chrono::milliseconds delay,
                                          std::function<void()> task, Priority priority) {
    TaskId id;
    {
        const std::lock_guard lock(mutex_);
        id = next_id_++;
        if (stopping_) return id;
        const Clock::time_point due = Clock::now() + delay;
        delayed_.emplace(std::pair(due, id), Delayed{std::move(task), priority});
        due_.emplace(id, due);
    }
    // Everybody may be sleeping until a later time, so one worker has to look
    // again. All of them are woken, because it is not known who sleeps longest.
    work_available_.notify_all();
    return id;
}

bool TaskRunner::cancel(TaskId id) {
    Delayed cancelled;  // destroyed after the mutex is released
    const std::lock_guard lock(mutex_);
    const auto it = due_.find(id);
    if (it == due_.end() || it->second <= Clock::now()) return false;
    const auto entry = delayed_.find({it->second, id});
    cancelled = std::move(entry->second);
    delayed_.erase(entry);
    due_.erase(it);
    return true;
}

// Moves delayed tasks to the ready queues when their time has come.
void TaskRunner::collect_due() {
    if (delayed_.empty()) return;
    const Clock::time_point now = Clock::now();
    while (!delayed_.empty() && delayed_.begin()->first.first <= now) {
        const auto first = delayed_.begin();
        ready_[index_of(first->second.priority)].push_back(std::move(first->second.task));
        due_.erase(first->first.second);
        delayed_.erase(first);
        work_available_.notify_one();
    }
}

void TaskRunner::work() {
    std::unique_lock lock(mutex_);
    while (true) {
        collect_due();
        if (!has_ready()) {
            if (stopping_) return;
            if (delayed_.empty()) {
                work_available_.wait(lock);
            } else {
                // A copy: the entry can be cancelled while we sleep.
                const Clock::time_point due = delayed_.begin()->first.first;
                work_available_.wait_until(lock, due);
            }
            continue;
        }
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
