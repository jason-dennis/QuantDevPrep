# The story

The log of a busy day has 200 GB. It does not fit into the memory. So another part of the program reads the file in pieces of a few megabytes and gives them to us, one after the other. Of course, a piece does not end exactly at the end of a line.

# What to build

Write the class `LogReader`:

- `add(piece)` gets the next piece of the log. `piece` is a `std::string_view` with any length, also 0. It can begin and end in the middle of a line, even in the middle of a number. After the call, the memory behind `piece` may be used for something else.
- `Summary summary() const` returns the result of everything so far, as if all pieces together were the whole text. If the last line has no line break yet, it counts as it is now. After that, more pieces can come, and they continue this line.

`summarize(text)` stays as it is.

# One new rule

A broken log can have a line with a billion characters. So a line with more than 1,000 characters, without the line break, is always a bad line, also in `summarize`. For such a line, do not store more than about 1,000 characters.

# The rules

- The result does not depend on how the text was divided.
- `LogReader` uses memory for the symbols and for at most one line. It does not store the pieces.
- It is fast for large pieces, and also for pieces with only one character.
- For large pieces, do not copy all lines. Only a line that is spread over several pieces has to be copied.

# Example

```
LogReader r;
r.add("A;1");
r.summary()       // one bad line: "A;1"
r.add("2;5\nB;");
r.summary()       // A with price 120000 and quantity 5,
                  // and one bad line: "B;"
```

# What I will ask

- The same file could be read with `mmap`. What would be easier, and what are the disadvantages?
- How do you test that the way of dividing never changes the result?
