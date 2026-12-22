# The story

The archive can store numbers now, but nobody can read them. Any number inside the final interval stands for the message, so it must be possible to go back from the number to the events.

# What to build

Add one method to `EventCoder`:

- `std::string decode(double value, std::size_t count) const` returns the message that belongs to a number. `value` is any number from the final interval of the message. `count` is how many events the message has. It throws `std::invalid_argument` if `value` is smaller than 0, if it is 1 or larger, or if it is not a number (NaN).

# The rules

- The result has exactly `count` characters. With `count` 0, it is empty.
- `decode` works for every number in the interval. The low end belongs to the interval, the high end does not. If `value` is exactly the border between two parts, it belongs to the right one.
- If you encode a message and decode the middle of its interval, you get the same message again.
- `encode` does not change.

# Example

The table is again N 5, C 3, T 2.

```
decode(0.38, 3)  -> "NCT"
decode(0.38, 1)  -> "N"
decode(0.38, 0)  -> ""
decode(1.0, 1)   -> std::invalid_argument
```

0.38 is in the first half, so the first event is `N`. Inside that half, 0.38 is between 0.25 and 0.4, so the second event is `C`. Inside that part, it is between 0.37 and 0.4, so the third event is `T`.

# What I will ask

- Why do we have to pass `count`? What could we put into the table instead, and what would it cost?
- `double` has 53 bits. About how many events fit into one number before the result is wrong?
