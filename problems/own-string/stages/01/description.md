# The story

A `const char*` is only an address. Nobody knows who has to delete the text, how long it is, and whether it is still there. A string class answers all of these questions. In interviews, it is the classic example for a class that owns something.

# What to build

Write the class `String`.

- `String()` creates an empty text.
- `String(text)` copies a text. `text` is a `std::string_view` or a `const char*` with a `'\0'` at the end. Neither of them is `explicit`.
- `size()` returns the number of characters, and `empty()` whether it is 0.
- `capacity()` returns how many characters fit without new memory.
- `c_str()` returns the address of the text. Behind the last character, there is always a `'\0'`. This is also true for an empty text.
- `s[i]` gives access to a character. For a string that is not `const`, it can be changed.
- `append(text)` and `s += text` add a text at the end. Both return a reference to the string.
- A `String` can be converted to a `std::string_view` automatically.

# Copying and moving

- A copy has its own memory. Changing one of them does not change the other.
- Moving takes over the memory without copying any characters. After that, the source is empty and can be used again. Both move operations are `noexcept`.
- Assigning a string to itself changes nothing.
- If there is no memory for a copy, the target of an assignment keeps its old text.

# The rules

- You may not use `std::string` or `std::vector`.
- A text can contain any character, also `'\0'`.
- If `append` needs more memory, the capacity at least doubles. So 1,000,000 times `append` with one character is fast.
- `s.append(s)` works, and so does every other part of the same string.
- An empty string has not asked for any memory.

# Example

```
String a = "hello";
String b = a;
b += " world";
b.size()               -> 11
a.size()               -> 5
b[0] = 'j';
std::string_view(b)    -> "jello world"
String c = std::move(b);
b.empty()              -> true
```

# What I will ask

- Which five special functions did you write, and when can you leave them out?
- What exactly goes wrong if the assignment does not check for the same object?
