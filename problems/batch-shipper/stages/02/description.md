# The story

At night, there is one log line every few minutes. The batch is not full before the morning, and until then nobody can see the lines on the server. So a line must not wait longer than a certain time.

# What to build

The constructor gets a third parameter. The old constructor with two parameters is not needed any more.

- `BatchShipper(Transport& transport, std::size_t max_lines, std::chrono::milliseconds max_age)`. `max_age` is the longest time that a line may wait in the shipper.

`submit`, `flush` and the destructor have the same meaning as before.

# The rules

- When the oldest waiting line has waited for `max_age`, all waiting lines are sent as one batch. This happens by itself, also if nobody calls a method any more. A small delay of a few milliseconds is fine.
- The time starts when the first line of a new batch is added. Lines that come later do not change it.
- A batch is never sent before its time is over, except when it is full, or because of `flush` or the destructor.
- When a batch has been sent, its time does not count any more. It must not cause another `send`.
- The destructor does not wait for the time. It sends the remaining lines immediately, also if `max_age` is one hour.
- All the rules from stage 1 still count, also that there is only one `send` at a time.

# Example

With `max_lines` 100 and `max_age` 100 ms:

```
time 0 ms      submit("a")
time 40 ms     submit("b")
time 100 ms    sends "a", "b"
time 300 ms    submit("c")
time 350 ms    flush()          sends "c"
time 400 ms    nothing happens
```

# What I will ask

- What does your additional thread do while there is nothing to send?
- When exactly do you have to wake it up?
- What can go wrong with `sleep_for(max_age)` in a loop?
