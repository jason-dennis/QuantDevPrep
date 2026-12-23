# The story

Most texts in real programs are short: names, symbols, single words. For each of them, we ask for memory and return it a moment later. But the object itself has to store an address and two numbers anyway. If we make it a little larger, a short text fits right inside. This is called small string optimization.

# What changes

- A text with up to 15 characters is stored inside of the object. For it, no method asks for memory.
- `String::kInside` is a public constant with the value 15.
- A `String` has at most 40 bytes.

The methods are the same as before.

# The rules

- `capacity()` of a new string is 15. An empty string can hold 15 characters without asking for memory.
- A string that has become longer is on the heap. After that, it does not have to come back, even if a shorter text is assigned.
- Moving a string on the heap still takes over its memory. Moving a short one copies the characters. In both cases, the source is empty after that, and its capacity is 15 again.
- `c_str()` still always works.
- Everything from stage 1 is still true.

# Example

```
String a = "MSFT";          // no memory from the heap
String b = std::move(a);    // no memory either
b += " is a long name now"; // now it is on the heap
b.capacity() >= 23          -> true
```

# What I will ask

- After the text was moved, an address from `c_str()` of the old string is not valid any more. When was this different before?
- Real libraries fit 15 or even 22 characters into 32 or 24 bytes. How do they do that?
