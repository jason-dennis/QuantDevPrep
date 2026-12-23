# The story

Often a missing message is only late and comes a moment later. But if it is really lost, somebody has to ask the exchange to send it again. If we ask too early, we create useless traffic. If the answer gets lost too, we have to ask once more.

Time is given in nanoseconds. It never gets smaller from one call to the next.

# What to build

- `FeedRecovery(on_message, wait, retry)` replaces the old constructor. `wait` is how long a gap may stay open before we ask for it. `retry` is the time between two requests for the same numbers. Both are of the type `Nanos`, which is `std::int64_t`, and larger than 0.
- `receive(now, number, message)` gets the current time as its first parameter. Everything else is the same as before.
- `std::vector<Range> requests(Nanos now)` returns the numbers that we should ask for at this moment. It is called regularly. The answer of the exchange comes in through `receive`, like every other message.
- `missing()` stays as it is.

# When do we ask for a number?

- A number begins to be missing at the moment when the first larger number is received.
- We ask for it for the first time when `wait` has passed since then: `requests(now)` includes it if `now` is at least that moment plus `wait`.
- After it was included in the result of `requests(now)`, it is included again when `now` is at least that time plus `retry`.
- As soon as the number is received, we do not ask for it any more.

Each number has its own times. If a part of a gap is received, nothing changes for the rest.

# The rules

- The ranges are in rising order and as long as possible: if two neighboring numbers are both in the result, they are in the same range.
- A single gap can have millions of numbers. Do not store something for each missing number.

# Example

`wait` is 10 and `retry` is 50.

```
receive(100, 1, ..)
receive(100, 5, ..)    // 2 to 4 are missing now
receive(105, 8, ..)    // 6 and 7 are missing now
requests(109)          -> {}
requests(110)          -> {2, 4}
receive(112, 3, ..)
requests(115)          -> {6, 7}
requests(160)          -> {2, 2}, {4, 4}
requests(165)          -> {6, 7}
```

# What I will ask

- A hundred programs use the same feed, and all of them lose the same message. What happens, and what can you do?
- How would you choose `wait` and `retry`?
