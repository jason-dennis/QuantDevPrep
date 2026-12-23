# The story

The exchange rates change once per hour. Then the table should be loaded again when somebody asks for the next time. But at this moment, other threads may still be reading the old table. We cannot take it away from them.

# What changes

- `get()` now returns a `std::shared_ptr<T>`. As long as somebody has it, this value stays alive. The class may now ask for memory.
- `void reset()` throws the value away. The next `get` creates a new one.
- `is_created()` returns whether there is a value now. After `reset`, it is `false`.

# The rules for `reset`

- It never waits for `create`, even if another thread is creating a value at this moment.
- A value that was thrown away is destroyed when the last thread gives it back. If `reset` is the last one, the destructor runs while no mutex is locked. So the destructor of a value may call methods of the same `LazyValue`.
- If `reset` is called while a value is being created, this value is already old. The thread that is creating it still gets it, because it asked before. But it is not stored. So every `get` that begins after `reset` returned gets a value whose `create` began after `reset`.

# The other rules

- `create` still never runs in two threads at the same time.
- Threads that wait for a value that turns out to be old create a new one, one after the other.
- `is_created()` does not wait for `create`.
- `get` may use a mutex now, but only for a moment if there is a value.

# Example

```
auto a = table.get();
auto b = table.get();       // the same object as a
table.reset();
table.is_created()          -> false
auto c = table.get();       // a new object, and a still works
```

# What I will ask

- How could `get` work without a mutex in this stage? What would be difficult about it?
- When the table is old, the next user has to wait for two seconds. How would you avoid that?
