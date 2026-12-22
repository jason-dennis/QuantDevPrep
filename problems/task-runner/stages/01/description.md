Write the class `TaskRunner`. It owns a fixed number of threads, called workers, and runs small jobs on them. A job, or task, is a function without parameters and without a result.

# What to build

- `TaskRunner(workers)` starts this number of worker threads. 0 throws `std::invalid_argument`.
- `post(task)` hands over a task and returns immediately. A worker runs the task later. It can be called from any thread, also from inside a running task.
- `wait_idle()` blocks the caller until the runner is idle: no task is waiting, and no task is running. Tasks that other tasks post in the meantime count too. After that, the runner can be used normally again. It is never called from inside a task.
- The destructor finishes all the work and then ends the threads. It runs every task that was posted, also those that a task posts while the destructor is already waiting. No task gets lost.

# The rules

- Tasks are started in the order in which they were posted. So with one worker, they also run one after the other in this order.
- With several workers, several tasks run at the same time. A long task must not keep the other workers from working.
- A finished task is destroyed before it counts as finished. So when `wait_idle` returns, objects that a task has captured, such as a `std::shared_ptr`, have been released.
- Workers without work sleep. They must not use the processor, so no loop that asks again and again.

You may assume that tasks do not throw exceptions. I will come back to that.

# Example

```
std::vector<int> order;
{
    TaskRunner r(1);
    r.post([&] { order.push_back(1); });
    r.post([&] { order.push_back(2); });
    // order is now 1, 2
    r.wait_idle();
    r.post([&] { order.push_back(3); });
}
// the destructor has waited for the last task
order  -> 1, 2, 3
```
