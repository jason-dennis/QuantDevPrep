Jobs are functions without parameters and without a result.

# What I need

- `TaskRunner(workers)` starts this number of threads. 0 throws `std::invalid_argument`.
- `post(task)` returns immediately, and some worker runs the task later. With one worker, tasks run in the order in which they were posted.
- `post` can be called from any thread, also from inside a task.
- Several tasks run at the same time if there are enough workers.
- `wait_idle()` blocks until no task is waiting and none is running. The runner can be used normally afterwards.
- The destructor runs all tasks that were posted, including those that other tasks post during the shutdown, and then ends the threads. No task gets lost.
- Workers without work sleep. They must not use the processor.

You may assume that tasks do not throw. I will come back to that.
