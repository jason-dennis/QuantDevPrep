# The story

The number alone is not enough. When there are many rejected orders, people want to read the messages from the exchange. A message has up to a few kilobytes, and in five minutes there can be several gigabytes of them. That does not fit into memory. So the messages have to go to a disk.

# The disk

The disk is a `Storage`, see `storage.h`. It has files, and each file has a number that you choose:

- `append(file, bytes)` adds bytes to the end of a file. If there is no file with this number, it is created.
- `read(file, offset, length)` returns `length` bytes of a file, starting at position `offset`. All of these bytes must exist.
- `remove(file)` deletes a complete file. There is no way to delete only a part of a file. The file must exist.

# What to build

- `RecentEvents(Storage& storage)` replaces the old constructor. The storage is empty at the beginning, nobody else uses it, and it lives longer than your object.
- `void record(Seconds now, std::string_view message)` replaces the old `record`. `message` is the text of the event. It can be empty, and it can contain any bytes, also zeros and line breaks.
- `count(now)` returns the same as in stage 1. It does not have to be `const` any more.
- `std::vector<std::string> messages(Seconds now, Seconds time)` returns all messages of the events that happened exactly at second `time`, in the order in which they were recorded. `now` is the current time. If there were no events at `time`, if they do not count any more, or if `time` is later than `now`, the result is empty.

# The rules

- No message stays in memory after a call has returned. A few numbers for every second are fine. The tests record 40 MB of messages and allow 200,000 bytes of memory.
- There are never more than 20 files at the same time.
- After every call of any method, the storage contains no messages that are older than 10 minutes. So old files have to be removed, also if there is only a call of `count` after a long break.
- One call of `messages` calls `read` at most once. It reads only the messages of this second, not those of others.
- Time still never goes backwards, and this counts for `now` in all methods together.

# Example

```
RecentEvents e(storage);
e.record(10, "a");
e.record(10, "");
e.record(11, "b");
e.messages(11, 10)   -> {"a", ""}
e.messages(11, 11)   -> {"b"}
e.messages(11, 12)   -> {}
e.messages(309, 10)  -> {"a", ""}
e.messages(310, 10)  -> {}
e.count(310)         -> 1
```

# What I will ask

- Why not one file for each second, and why not one big file?
- What happens to the data if our program crashes? Which guarantee would you give?
