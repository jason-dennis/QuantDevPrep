# The story

A `double` is full after a few dozen events, and one day has millions. So the number has to become a list of bytes that can be as long as necessary.

# The idea

Work with whole numbers instead of `double`. Keep the interval as a low end and a size, for example with 32 bits each. When the size gets small, the first byte of the low end is almost certain. Write this byte to the output and shift the low end and the size 8 bits to the left. Then there is room for the next events.

# What to build

Add two methods to `EventCoder` and improve one:

- `std::vector<std::uint8_t> pack(std::string_view events) const` compresses a message of any length. It throws `std::invalid_argument` for an unknown event.
- `std::string unpack(std::span<const std::uint8_t> bytes, std::size_t count) const` returns the message again. `bytes` is the result of `pack` from a coder with the same table, and `count` is the number of events in the message.
- `fitted(sample)` now accepts samples of any length. The weights must still add up to at most 65,535, so for long samples you have to scale them down.

`encode`, `decode` and the other methods stay as they are.

# The rules

- The result of `pack` has at most `bits(events) / 8` bytes, plus 1 %, plus 16 bytes.
- You choose the format of the bytes yourself. Only your own `unpack` has to understand it.
- `unpack` gets files from a disk, and they can be damaged. If bytes are missing or wrong, the events may be wrong, but the result still has exactly `count` events from the table. `unpack` never reads outside of `bytes`, and `bytes` can be empty.
- For `fitted` with up to 65,535 events, the weights are the exact counts, as before.
- For `fitted` with more events, the shares stay almost the same, and every event of the sample keeps a weight of at least 1. The sample can contain all 256 different codes.

# Example

```
EventCoder c({{'N', 90}, {'C', 8}, {'T', 2}});
// message: 100,000 events with these shares
c.bits(message) / 8          -> about 6,800
c.pack(message).size()       -> about 6,800
c.unpack(c.pack(message), 100'000) == message
```

With one byte per event, the same message needs 100,000 bytes.

# Think about

- What if you have already written a byte, and later it turns out that it should be larger by one?
- What if the two sides do not round in the same way?

# What I will ask

- How large can the weights get compared to the size of the interval? What goes wrong if they are too large?
- How could the coder adapt its table while it works, without sending the table along?
