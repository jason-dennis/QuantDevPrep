# The story

Many threads use a table with a hundred thousand small entries. Two threads must not change the same entry at the same time, so every entry has its own lock. A `std::mutex` needs 40 bytes or more, which is larger than the entry itself.

There are three situations:

- Nobody else wants the entry. This happens almost always.
- Another thread has it, but only for a few nanoseconds. Then it is best to look again immediately.
- Another thread has it for much longer. Then it is a waste to look again and again.

In this stage, you solve the first two and find a simple answer for the third.

# What to build

Write the class `PatientLock`. A new lock is free. The thread that has the lock is called its owner.

- `lock()` waits until the lock is free and takes it. When the function returns, the calling thread is the owner.
- `try_lock()` never waits. If the lock is free, it takes it and returns `true`. If another thread has it, it returns `false`.
- `unlock()` makes the lock free again. Only the owner calls it.

Because of these names, the class also works with `std::lock_guard` and `std::unique_lock`.

# The rules

- At most one thread is the owner at any time.
- `sizeof(PatientLock)` is at most 4 bytes.
- `lock()` first tries a limited number of times in a short loop, for example 100 times. Call `cpu_relax()` between two attempts. It is in `cpu_relax.h` and tells the processor that you are only waiting. After that, call `std::this_thread::yield()` between the attempts, so that other threads can run.
- `try_lock()` must not fail without a reason. If the lock is free and no other thread wants it, it always succeeds.
- Everything that a thread wrote before `unlock()` is visible to the next owner. TSan checks this.
- Do not use another lock inside, such as `std::mutex` or a semaphore. Only use `std::atomic`.
- Nobody calls `lock()` while already being the owner. You do not have to detect that.
- Waiting threads can get the lock in any order.

# Example

```
PatientLock l;
l.lock();
l.try_lock()  -> false     // it is taken
l.unlock();
l.try_lock()  -> true
l.unlock();
```

# What I will ask

- Which memory order does each operation need? What could go wrong without it?
- Ten threads are waiting. What happens to the memory of the lock if all of them try to write to it all the time?
- When is it a mistake to wait in a loop at all?
