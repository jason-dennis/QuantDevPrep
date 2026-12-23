# The story

Every evening, a program reads the log of the day and calculates a few numbers for each symbol. At the beginning, there were 1,000 trades per day. Now there are a million, and the program is not finished in the morning. The result is right, so everybody trusts it. Make it fast, but do not change the result.

# What is already there

The file has a working function `summarize(text)`. Each line of `text` is one trade: symbol, price and quantity, separated by semicolons.

```
ABC;12.5;100
XY;3;20
```

The result is a `Summary` with a `Stats` for each symbol and the number of bad lines. Prices are stored as whole numbers in units of 1/10000, so 12.5 becomes 125000.

# What to build

- `summarize(text)` with exactly the same result as before, but fast.

# Which lines are valid?

This is what the old code does. Everything else is a bad line and is only counted.

- A line has exactly three fields. The symbol has at least one character, and every character except `;` is allowed.
- The price has 1 to 6 digits. After that, there can be a point with 1 to 4 more digits. It is larger than 0.
- The quantity has 1 to 6 digits and is larger than 0.
- There are no spaces and no signs in numbers. A `\r` at the end of the line makes the quantity wrong.
- An empty line is a bad line too. But after the last line break, there is no line any more: `"A;1;1\n"` has one line.

# The rules

- 1,000,000 lines take less than a second or two.
- Your code may ask for memory only when it sees a symbol for the first time. For all other lines, there is no `new`, not even a hidden one.
- All sums fit into 64 bits.
- `Stats` and `Summary` stay as they are.

# Example

```
summarize("A;1.5;10\nB;7;1\nA;1.25;30\nA;x;1\n")
    -> A: trades 2, volume 40, value 525000,
          low 12500, high 15000
       B: trades 1, volume 1, value 70000,
          low 70000, high 70000
       bad_lines 1
```

The value of A is 15000 * 10 + 12500 * 30.

# What I will ask

- Which of the changes brought the most? How did you find out?
- `std::map` with a `std::string` as the key: how do you search in it with a `std::string_view` without creating a string?
