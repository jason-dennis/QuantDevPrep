# The story

After one day, somebody wrote `[note:closed` and forgot the closing bracket. For our program, the bracket was open until the end of the page, and all the rows after it were gone. One mistake must not cost us the whole sheet, and we want to tell people where it is.

# The new rules for brackets

- As before, a `]` closes the nearest `[` that is still open.
- A `[` that is never closed is an ordinary character. It does not begin a tag, and it does not stop the lines after it from beginning new rows and cells.
- A `]` without an open `[` is an ordinary character too.

These rules count for `Sheet`, `read_tags` and `find_tags`.

# What to build

Add one struct, and one method to `Sheet`:

```
struct Mistake {
    std::size_t line;
    std::size_t column;
    char symbol;

    bool operator==(const Mistake&) const = default;
};

const std::vector<Mistake>& mistakes() const;
```

- `mistakes()` returns every bracket without a partner in the whole page, from the beginning to the end. Text outside of the table counts too. If everything is fine, the list is empty.
- `line` is the number of the line, and the first line is 1.
- `column` is the position in this line, counted in bytes, and the first byte is 1.
- `symbol` is the bracket itself, `[` or `]`.

# The rules

- A copy of a sheet has the same mistakes.
- 200,000 mistakes in one page must not take much longer than a page without mistakes. This counts for all three.

# Example

```
%
| Hours
%
| 09:00 [note:closed on Monday
| 14:30 [time:14:30]
```

```
row_count()  -> 1
cell(0, 0)   -> "09:00 [note:closed on Monday"
cell(0, 1)   -> "14:30 [time:14:30]"
mistakes()   -> line 4, column 9, symbol '['
```

# What I will ask

- With these rules, which mistakes do we report in the wrong place?
- What would you change in the format so that this is easier?
