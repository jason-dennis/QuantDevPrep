# What is new

The program now has several threads. All methods can be called from any of them at the same time. There are no new methods, but one new promise:

- When `unsubscribe` returns, the handler is not running any more in any other thread, and it will never be called again. So the caller can safely delete everything that the handler uses.

# The rules

- A handler may still use the bus, also `unsubscribe` for itself. Then `unsubscribe` cannot wait for its own call. It returns at once.
- While a handler runs, other threads can still use the bus. So one slow handler does not stop the others. The same handler can run in several threads at the same time.
- If a handler throws an exception, it goes to the one who called `publish`. The bus still works after that, and `unsubscribe` does not wait forever.
- No two handlers that run at the same time in different threads unsubscribe each other.

# What I will ask

- Why must you not hold the mutex while a handler runs? Name two problems.
- What could go wrong if `unsubscribe` did not wait?
