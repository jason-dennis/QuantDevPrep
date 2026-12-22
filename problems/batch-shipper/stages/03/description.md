# The story

Today, the server needed two seconds for an answer. During this time, every thread that wanted to write a log line was stuck in `submit`, also the one that sends our orders. That must not happen again.

# What to build

From now on, the network must not slow down `submit`. The shipper takes a line, and the sending happens in the background. But the memory has a limit too.

- `BatchShipper(transport, max_lines, max_age, max_held)` is the new constructor. `max_held` is a `std::size_t`, the largest number of lines that the shipper holds at the same time. It throws `std::invalid_argument` if `max_held` is smaller than `max_lines`, or if `max_lines` is 0. The constructor with three parameters still exists, and then `max_held` is the same as `max_lines`.
- `submit(line)` adds a line and returns immediately if there is room. If the shipper already holds `max_held` lines, it waits until there is room again.
- `bool try_submit(std::string line)` never waits. If there is room, it adds the line and returns `true`. Otherwise it returns `false`, and the line is not added.
- `flush()` makes sure that all lines are sent that were added before this call. It returns when this is done. It does not have to wait for lines that other threads add in the meantime.
- `std::size_t lost() const` returns how many lines were lost in total, see below.
- The destructor sends everything that is left and then returns.

# The rules

- A line is held from the moment when it is added until the `send` with this line has returned. So lines count while they are being sent.
- A batch has at most `max_lines` lines. If more are waiting, they are sent in several batches, one after the other.
- A batch is sent when `max_lines` lines are waiting, when the oldest one is as old as `max_age`, or because of `flush` or the destructor. While another `send` is running, a line can get older than `max_age`. Then it is sent right after that.
- `send` can throw an exception now. Then all lines of this batch are lost: they are not held any more, they are not sent again, and `lost()` grows by their number. After that, the shipper works as before. A `flush` that waited for these lines returns too.
- Order, and only one `send` at a time: as before.

# Example

`send` takes 300 ms, `max_lines` is 2, `max_age` is one hour and `max_held` is 3.

```
try_submit("a")  -> true
try_submit("b")  -> true    // "a", "b" are being sent now
try_submit("c")  -> true
try_submit("d")  -> false   // 3 lines are held
submit("e")      waits until "a", "b" have arrived
flush()          waits until "c", "e" have arrived
```

# What I will ask

- What would you do with a lost batch in a real system? What if the server did receive it?
- What is better for a trading system: to wait, to throw away the newest line, or to throw away the oldest one?
