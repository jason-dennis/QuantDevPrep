# The story

Now the real network. It knows nothing about messages. One call of `feed` can contain half a message, or the end of one message, three complete ones and the beginning of another.

# What to build

The class has the same methods as in stage 1. But now `feed(bytes)` accepts any piece of the stream:

- `bytes` can begin and end anywhere, also between the two bytes of a length. It can be empty.
- `on_message` is called during the `feed` that delivers the last byte of a message. For an empty message, this is the second byte of its length.

# The rules

- The messages are exactly the same as if the whole stream came in a single call.
- If a message is completely inside `bytes`, including its length, the view for `on_message` points directly into `bytes`. This message is not copied.
- Only for messages that are spread over several calls, you keep a copy of the first part.
- When `feed` returns, the caller can reuse or delete the memory of `bytes`. So do not keep any view into it.

# Example

```
feed(0 2 h)          -> nothing yet
feed(i 0)            -> on_message("hi")
feed(3 b y e 0 1)    -> on_message("bye")
feed(x)              -> on_message("x")
```

In the second call, the 0 after the `i` is already the first byte of the next length.

# What I will ask

- What do you have to keep between two calls, and how much memory can it need?
- How would you test this?
