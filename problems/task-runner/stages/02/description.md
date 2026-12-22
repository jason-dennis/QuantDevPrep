Two things happened in production. A long list of unimportant tasks delayed an urgent one. And a task threw an exception, which ended the whole process.

# What to build

Add this enum to `task_runner.h`, outside the class:

```
enum class Priority { High, Normal, Low };
```

And change `TaskRunner`:

```
void post(std::function<void()> task,
          Priority priority = Priority::Normal)
std::size_t failed() const
```

# Priorities

- When a worker is free, it takes a waiting task with the highest priority: first all `High` tasks, then `Normal`, then `Low`.
- Tasks with the same priority are started in the order in which they were posted.
- A task that is already running is never interrupted, not even for a `High` task.
- The destructor still runs all tasks, whatever their priority.

# Tasks that throw

- A task may throw anything, not only a `std::exception`. For example, `throw 42;` is possible.
- The exception must not leave the worker. The task counts as finished, and the worker goes on with the next one.
- `failed()` is the number of tasks that have ended with an exception so far. It can be called from any thread. When `wait_idle` returns, it includes every task that has run until then.
- Failed tasks are also destroyed before they count as finished, as in stage 1.

# Example

There is one worker, and it is busy with a long task. Meanwhile, these tasks are posted:

```
post(l1, Low)
post(n1)
post(h1, High)
post(n2)
post(h2, High)

They run in this order: h1, h2, n1, n2, l1
```

# What I will ask

If there is always something important to do, unimportant tasks never run. For this version that is acceptable. How would you change it?
