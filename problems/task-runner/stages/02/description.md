Two things happened in production. A long list of unimportant jobs delayed an urgent one, and a job threw an exception and the whole process was gone.

# What I need

```
enum class Priority { High, Normal, Low };
void post(std::function<void()> task, Priority priority = Priority::Normal)
std::size_t failed() const
```

- A free worker always takes a waiting task with the highest priority. Tasks with the same priority run in the order in which they were posted.
- A task that is already running is never interrupted.
- If a task throws anything, the worker survives and takes the next task. `failed()` counts these tasks.
- After `wait_idle()`, `failed()` includes every task that has run.

If there is always something important to do, unimportant jobs never run. For this version that is acceptable, but tell me how you would change it.
