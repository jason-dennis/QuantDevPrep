# The story

An exchange sends us messages: prices, trades, news. On the wire, they are one long sequence of bytes, and nothing marks the end of a message. So the sender writes the length in front of every message:

- First there are two bytes with the length of the message. The more significant byte comes first. The length is the first byte times 256 plus the second byte. Both bytes count as numbers from 0 to 255.
- Then come exactly that many bytes. This is the message itself.
- Then the next length follows directly, without anything in between.

For example, a message of 300 bytes begins with the bytes 1 and 44, because 1 * 256 + 44 is 300.

# What to build

- `FrameReader(on_message)` creates a reader. `on_message` is a function that the reader calls once for every message. It gets the message as a `std::string_view`, without the two bytes of the length. This view is only valid during the call.
- `feed(bytes)` gives bytes from the network to the reader. It calls `on_message` for every message in `bytes`, in their order, and then returns.

# The rules

- In this stage, `bytes` always contains only complete messages. There can be none, one or many.
- `feed` can be called many times.
- A message can have any length from 0 to 65,535. For a length of 0, `on_message` is called with an empty view.
- A message can contain any bytes, also zeros.

# Example

The numbers are single bytes, and the letters are characters:

```
feed(0 2 h i 0 0 0 3 b y e)
    -> on_message("hi")
    -> on_message("")
    -> on_message("bye")
```

# What I will ask

- Why does it matter which byte of the length comes first?
- What happens in your code if a byte of the length is larger than 127?
