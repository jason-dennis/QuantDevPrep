Some tasks should run later, for example "ask again in 50 milliseconds". And if the answer arrives earlier, the task should not run at all.

# What to build

Add these to the class `TaskRunner`. `TaskId` is inside the class too, so from outside its name is `TaskRunner::TaskId`:

```
using TaskId = std::uint64_t;
TaskId post_after(
    std::chrono::milliseconds delay,
    std::function<void()> task,
    Priority priority = Priority::Normal)
bool cancel(TaskId id)
```

- `post_after` hands over a task that must not start before `delay` has passed. It returns immediately, with an id for `cancel`. Every id is different.
- `cancel` tries to prevent this task from running. It returns `true` if that worked. Then the task never runs, and it has been destroyed when `cancel` returns.

Both can be called from any thread.

# The life of a delayed task

A delayed task is first pending. When its delay is over, it becomes due.

- When a task becomes due, it is put into the queue of its priority, as if it were posted at this moment. From then on it is a normal task. If all workers are busy, it has to wait, so it can start later than its time, but never earlier.
- Tasks that become due at different times go into the queue in the order of these times.
- A pending task does not occupy a worker. A runner with one worker can have a thousand pending tasks and still run other tasks.

# When does cancel return false?

- The task is already due, even if it is still waiting for a free worker. It will run.
- The task is running or has finished.
- The task was already cancelled.
- The id does not exist.

So for every id, either `cancel` returns `true` or the task runs, never both.

# Pending tasks at the end

- `wait_idle` does not wait for pending tasks. It does wait for tasks that are due.
- The destructor does not wait for pending tasks either. It destroys them without running them. Tasks that are already due still run.

# Example

```
TaskRunner r(1);
auto a = r.post_after(50ms, ask_again);
auto b = r.post_after(60ms, ask_somebody_else);
// ask_again never runs
r.cancel(a)  -> true
// already cancelled
r.cancel(a)  -> false
// returns immediately, b is only pending
r.wait_idle();
// after about 60 ms, ask_somebody_else runs
// now it is too late to cancel it
r.cancel(b)  -> false
```
