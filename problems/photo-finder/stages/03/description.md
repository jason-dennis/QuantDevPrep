# The story

The users do not write C++. They have a search field and type something like this:

```
tag:beach and not (tag:cat or size:5000000)
```

# What to build

- `FilterPtr parse_filter(std::string_view text)` turns this text into a filter. If the text is not a correct search, it throws `std::invalid_argument`.

# The conditions

- `tag:NAME` is the same as `has_tag(NAME)`. The name has at least one character. It ends at the next space or bracket.
- `size:NUMBER` is the same as `larger_than(NUMBER)`.
- `year:NUMBER` matches exactly this year. `year:FIRST-LAST` is the same as `taken_between(FIRST, LAST)`. If `FIRST` is larger than `LAST`, the text is not correct.

A `NUMBER` has only digits, and at least one. It must fit into the type of the parameter: `long` for the size and `int` for the year.

# The combinations

- `not` negates what comes directly after it: a condition, something in brackets, or another `not`.
- `and` binds stronger than `or`. So `a or b and c` means `a or (b and c)`.
- Several `and` or several `or` in a row are evaluated from left to right.
- Round brackets work as usual.

# The rules

- Words are separated by one or more spaces. Around brackets, no space is needed. There can also be spaces at the beginning and at the end. There are no other kinds of white space.
- Everything is in lower case, except for the names of tags. `AND` is not correct.
- After a complete condition, only `and`, `or`, `)` or the end of the text can follow.
- An empty text is not correct.

# Example

```
year:2021 and not tag:cat              correct
tag:a or tag:b and (tag:c)             correct
not not tag:a                          correct
tag:a tag:b                            wrong
tag:a and                              wrong
(tag:a                                 wrong
year:2021-2019                         wrong
size:12kb                              wrong
```

# What I will ask

- What would you add so that the user sees where the mistake is?
- How could you make the search faster without changing the result, if `tag` is much slower than `year`?
