# The story

If a single byte is lost, the reader takes the wrong bytes for a length, and everything after that is garbage. We cannot repair this, but often we can notice it: a length that is larger than any real message must be wrong. Then we close the connection and open a new one.

# What to build

- `FrameReader(on_message, max_length)` gets a second parameter, a `std::size_t`. `max_length` is the length of the longest message that our feed can contain. The default is 65,535, so the constructor also works with one parameter.
- `bool feed(std::string_view bytes)` now returns whether the stream is fine. It returns `true` if no wrong length was found, and `false` otherwise.
- `void reset()` prepares the reader for a new connection. It forgets an unfinished message and a wrong length. After that, the reader works like a new one with the same parameters.

# When a length is wrong

- A length is wrong if it is larger than `max_length`.
- `feed` reports all messages before the wrong length, then ignores the rest of `bytes` and returns `false`.
- This happens in the call that delivers the second byte of the length. Do not wait for the message itself.
- From then on, every `feed` ignores its bytes, reports nothing and returns `false`, also for empty `bytes`. Only `reset()` ends this.

# reset() inside of on_message

The function `on_message` is allowed to call `reset()` of the same reader, for example if the exchange sends a message that says goodbye. Then:

- The rest of the current `bytes` belongs to the old connection. It is ignored, and nothing of it is reported.
- This `feed` returns `true`.
- The view that `on_message` is looking at stays valid until `on_message` returns, also after the call of `reset()`.

# Example

```
FrameReader r(on_message, 5);
r.feed(0 5 h e l l o)    -> on_message("hello"), true
r.feed(0 1 a 0 6)        -> on_message("a"), false
r.feed(0 1 b)            -> false
r.reset();
r.feed(0 1 c)            -> on_message("c"), true
```

# What I will ask

- This check does not find every error. What would you add to the protocol?
- `on_message` could also destroy the reader. What would happen then?
