Our packets are 2 KB. Building one and then moving it into the queue copies all of it. The producer should build it directly in the queue, and the consumer should read it there.

# What I need

```
// Producer thread
T* claim();      // the next free slot, or nullptr if the queue is full
void publish();  // make the claimed slot visible

// Consumer thread
T* front();      // the oldest element, or nullptr if the queue is empty
void pop();      // give the slot back
```

- The consumer does not see a claimed slot until `publish`. Calling `claim` again before that returns the same slot.
- `front` can be called several times and returns the same element until `pop`.
- `publish` is only called after a successful `claim`, and `pop` only after a successful `front`.
- A claimed slot can still contain old data. The producer has to overwrite it.
- Everything from the earlier stages still works and can be mixed with this.
