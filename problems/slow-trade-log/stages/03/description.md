# The story

The computer has 32 cores, and our program uses one of them. A log that is already in the memory can be divided between several threads. But the result has to be exactly the same as before. The numbers go to the tax office.

# What to build

- `Summary summarize_parallel(std::string_view text, std::size_t threads)` returns the same as `summarize(text)`, but uses up to `threads` threads at the same time. `threads` is at least 1.

# The rules

- Every line is handled exactly once, by exactly one thread, no matter where the text is divided.
- The work is divided evenly if all lines have about the same length.
- The threads do not wait for each other while they read. No mutex for each line, and no atomic numbers for each trade.
- It works for every text and every number of threads, also if there are more threads than lines, or if one line is longer than the share of a thread.
- When the function returns, all its threads have ended.

# Example

```
summarize_parallel("A;1;1\nB;2;2\nA;3;3\n", 2)
```

18 characters and 2 threads: the middle is in the second line. So this line belongs completely to one of the two threads. At the end, the numbers for A from both threads are put together.

# What I will ask

- With 32 threads, it is not 32 times as fast. What are possible reasons?
- Which numbers in `Stats` can be put together easily? And what about a median?
