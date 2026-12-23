# The story

Somebody writes `path + "/" + name + ".txt"`. This looks harmless. But if every `+` creates a new string, the beginning of the text is copied three times, and we ask for memory three times. We can do better.

# What to build

- `a + b` returns a new string. `a` is a `String`, and `b` is everything that can become a `std::string_view`, also another `String`. `a` does not change.
- If `a` is an rvalue, for example the result of another `+`, its memory is used again if there is enough space.
- `reserve(count)` makes sure that `count` characters fit without new memory. The text does not change. The capacity never becomes smaller.
- `String::concat({a, b, c, ...})` returns all texts together in one string. It asks for memory at most once, no matter how many texts there are.
- All comparisons `==`, `!=`, `<`, `<=`, `>`, `>=` work between two strings, and between a string and a `std::string_view` or a `const char*`, in both orders. They compare the characters in the same way as `std::string_view`.

# The rules

- A chain of `+` with a text of 10,000 parts takes a time proportional to the length of the result.
- `concat` works if one of the texts is a part of another string or if the list is empty.
- A result with up to 15 characters needs no memory.
- Everything from the stages 1 and 2 is still true.

# Example

```
String path = "/home/ann";
String file = path + "/" + "notes" + ".txt";
file == "/home/ann/notes.txt"          -> true
"/a" < path                            -> true
String::concat({"a", path, "b"}).size()  -> 11
```

# What I will ask

- What does the version of `+` for an rvalue return: a reference or a value? What would be dangerous about a reference?
- `a = a + b` and `a += b` have the same result. What is the difference?
