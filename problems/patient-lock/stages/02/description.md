# The story

One thread loads an entry from the disk and keeps the lock for half a second. In the meantime, all waiting threads run in circles, and whole processor cores are busy with nothing. The waiting threads should sleep, and the owner should wake them up.

# What to build

The methods are the same as in stage 1. What happens inside `lock()` and `unlock()` changes:

- `lock()` still begins with the short loop. If that is not enough, the thread goes to sleep until the lock is given back. It does not call `yield()` in a loop any more.
- `unlock()` makes the lock free. If a thread could be asleep, it wakes one up.
- `try_lock()` still never waits.

Since C++20, `std::atomic` has the methods you need:

- `wait(old)` puts the thread to sleep as long as the value is equal to `old`. If the value is already different, it returns immediately. It can also wake up without a reason.
- `notify_one()` wakes one thread that sleeps in `wait` on this atomic.
- `notify_all()` wakes all of them.

# The rules

- A sleeping thread uses almost no processor time. The tests keep the lock for 500 milliseconds and measure less than 100 milliseconds for the waiting thread.
- No thread is forgotten. If five threads are asleep, all five get the lock sooner or later, also if other threads call `try_lock()` in between.
- If no thread can be asleep, `unlock()` does not call `notify_one()` or `notify_all()`. This is the most common case, and it has to stay fast.
- Do not sleep for a fixed time and look again. The thread has to be woken up.
- `sizeof(PatientLock)` is still at most 4 bytes.

# Example

```
thread A    lock()        A is the owner
thread B    lock()        B sleeps
thread C    lock()        C sleeps
thread A    unlock()      B or C wakes up
thread B    is the owner
thread B    unlock()      C wakes up
```

Look at the last step carefully. When B calls `unlock()`, how does it know that C is still asleep?

# What I will ask

- A thread decides to sleep, and exactly at this moment the owner calls `unlock()`. Why is the wake-up not lost?
- One thread unlocks, and the next owner immediately deletes the object that contains the lock. Is that a problem for you?
