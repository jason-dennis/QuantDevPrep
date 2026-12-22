# The story

Many threads of our program write log lines, and a server collects them. The network is slow, but it does not matter much whether we send one line or fifty. So we collect lines and send them together. Such a group is called a batch.

The connection to the server is a `Transport`, see `transport.h`. It has one method, `send(lines)`, which sends a list of lines and returns when they have arrived. It is not made for several threads: nobody may call `send` while another call is still running.

# What to build

Write the class `BatchShipper`. All threads share one object of it.

- `BatchShipper(transport, max_lines)` creates a shipper without any lines. `transport` is the connection it uses, and `max_lines` is the largest number of lines in one batch. It throws `std::invalid_argument` if `max_lines` is 0.
- `submit(line)` adds one line at the end. If there are `max_lines` lines now, it sends all of them as one batch before it returns.
- `flush()` sends all lines that are waiting as one batch before it returns. If there are none, it does nothing and does not call `send`.
- The destructor does the same as `flush()`.

# The rules

- Several threads can call `submit` and `flush` at the same time. There is never more than one call of `send` at a time.
- The shipper never keeps more than `max_lines` lines, not even for a moment.
- Lines are sent in the order in which they were added. The lines of one thread always stay in their order.
- Every line is sent exactly once.
- `submit` may take as long as `send`. We will change that in stage 3.
- In this stage, `send` never throws an exception.
- When the shipper is destroyed, no other thread uses it any more.

# Example

```
BatchShipper s(transport, 3);
s.submit("a");
s.submit("b");
s.submit("c");     // sends "a", "b", "c"
s.submit("d");
s.flush();         // sends "d"
s.flush();         // sends nothing
s.submit("e");
// the destructor sends "e"
```

# What I will ask

- What is protected by your lock, and what would happen without it during `send`?
- What would you do if several programs on the same machine wanted to share one shipper, and not only several threads?
