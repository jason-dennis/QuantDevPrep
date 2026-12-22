# The story

Every `append` is a call to the operating system. On a bad day, there are 100,000 events per second, and so many small calls are too much. It is much better to write a few large pieces.

# What to build

All methods and their results are the same as in stage 2. What changes is when you write to the storage:

- Collect messages in memory, and write them together with one `append`.
- Every `append` has at least 64 KB, which is 65,536 bytes. Only the last `append` to a file may be smaller.

# The rules

- Up to 128 KB of messages can be in memory now, and in addition the one that is being recorded. A single message can be larger than all of that.
- `count` and `messages` always return complete results. They include messages that are not in the storage yet.
- `messages` still calls `read` at most once. If all messages of this second are still in memory, it does not call `read` at all.
- The messages of one second can be partly in the storage and partly in memory. The order in the result is still the order in which they were recorded.
- There are still never more than 20 files, and nothing in the storage is older than 10 minutes.
- Only call `remove` for files that exist. If you never wrote a file, you must not remove it.
- You do not have to write the rest when the object is destroyed.

# Example

```
e.record(10, "a");
e.record(10, "b");       // no append so far
e.messages(10, 10)       -> {"a", "b"}, without read
```

One test records 100,000 messages with 100 bytes each. In stage 2, this could mean 100,000 calls of `append`. Now at most 180 are allowed.

# What I will ask

- What is lost now if the program crashes?
- What would you change if `record` must never wait for the disk?
