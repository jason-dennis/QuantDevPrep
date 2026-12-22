# The story

Some threads have other work to do. They want to wait for the lock, but not forever. If they do not get it in time, they give up and come back later.

# What to build

Add one method to `PatientLock`:

- `bool try_lock_for(std::chrono::nanoseconds timeout)` waits for the lock, but at most for the time `timeout`. It returns `true` as soon as it has the lock, and then the calling thread is the owner. It returns `false` if the time is over and the lock is still taken.

With this method, `std::unique_lock guard(lock, 10ms)` works too.

# The rules

- It never returns `false` before the time is over.
- If `timeout` is 0 or negative, it does not wait. It takes the lock if it is free and returns `false` if it is not. A few attempts in the short loop are fine.
- Waiting needs very little processor time. The tests wait for 600 milliseconds and allow 200 milliseconds of processor time.
- `std::atomic::wait` has no time limit, so here you may sleep for a short time and look again. The thread may notice up to a few milliseconds late that the lock is free.
- A thread that gives up leaves nothing behind. The lock belongs to its owner as before, and all threads that sleep in `lock()` still get their turn.
- `lock()`, `try_lock()` and `unlock()` keep all the rules from stage 2.

# Example

```
PatientLock l;
l.lock();
// in another thread:
l.try_lock_for(50ms)  -> false, after at least 50 ms
l.unlock();
// in another thread:
l.try_lock_for(50ms)  -> true, immediately
```

# What I will ask

- Which possibilities do you have to wait with a time limit, and what does each of them cost?
- Suppose a thread is woken up exactly when its time is over, and it gives up. Who gets the lock now?
