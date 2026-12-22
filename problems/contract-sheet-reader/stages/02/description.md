# The story

Some people on the desk now mark the important values, so that a program can find them:

```
[time:09:00-14:30] main session
[note:short day, only [time:09:00-13:00], see [this mail]]
```

Such a mark is called a tag. It has a kind, for example `time`, and a body, for example `09:00-14:30`.

# How tags are written

- A tag is `[`, then the kind, then `:`, then the body, then `]`.
- The kind has one or more letters from `a` to `z`. Nothing else is allowed in it, no capital letters, digits or spaces.
- The body can contain anything, also line breaks, other colons and other tags. It can be empty.
- Brackets can be inside other brackets. A `]` always closes the nearest `[` that is still open.
- A pair of brackets that does not begin with a kind and a colon, like `[this mail]`, is not a tag. It is ordinary text. But there can be tags inside it, and they count.

# What to build

Two functions outside of the class, and one struct:

```
struct Tag {
    std::string_view kind;
    std::string_view body;
};

std::vector<Tag> read_tags(std::string_view text);

std::vector<std::string_view> find_tags(
    std::string_view text, std::string_view kind);
```

- `read_tags(text)` returns the tags in `text` that are not inside another tag, from left to right. `text` is usually a cell or the body of a tag.
- `find_tags(text, kind)` returns the bodies of all tags of this kind, also of those inside other tags. They are ordered by the position of their `[`. The kind has to match completely.

One thing changes in `Sheet`: while a bracket is open, a line that starts with `%` or `|` does not begin a new row or cell. It belongs to the text. This also counts for brackets that were opened before the first row. What matters is whether a bracket is open at the beginning of the line.

# The rules

- Bodies are returned exactly as they are written, with all spaces and inner brackets.
- All views point into `text`. Nothing is copied.
- In this stage, every bracket has a partner.
- A text can have several megabytes, and 100,000 brackets can be inside each other. Your code needs linear time and must not run out of stack.

# Example

```
text = "[time:9] [note:a [time:10] [b [time:11]]]"

read_tags(text)
    -> kind "time", body "9"
       kind "note", body "a [time:10] [b [time:11]]"
find_tags(text, "time")  -> "9", "10", "11"
find_tags(text, "date")  -> {}
```

This table has only one row with two cells, because the second `|` is inside a bracket:

```
%
| Contract
| Hours
%
| Gold [note:first line
| still the same note]
| [time:08:20-13:30]
```

# What I will ask

- Would a regular expression be enough for this?
- How long does your code take for 100,000 nested brackets, and how much of the stack does it use?
