# What is new

The server has 100,000 clients, and each of them sends many heartbeats. In production, the memory of the last version grew until the server stopped. And somebody has measured that each heartbeat asks for memory, which is slow.

There are no new methods. Two new rules:

- If the client is already known, `heard` must not allocate any memory. This is also true for `set_timeout`.
- The memory depends only on the number of clients, and not on the number of heartbeats.

Everything else works as before, and it must still be fast.

# What I will ask

- A common solution is a heap in which old entries stay until they are at the top. What would be the problem here?
- What else could you use if the timeouts did not have to be exact?
