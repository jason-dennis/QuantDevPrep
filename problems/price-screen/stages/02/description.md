# The story

A strategy asks for the price again and again. Most of the time, nothing has changed, and then it should not calculate everything again. To compare the values does not help: the same price can be stored twice, and this can be important.

# What to build

- `bool load_if_new(std::uint64_t& version, T& value) const`. `version` belongs to the reader and says which value they have seen last. A reader begins with 0, which means that they have not seen anything. If a newer value was stored since then, the method writes this value into `value`, changes `version`, and returns `true`. Otherwise, it returns `false` and changes nothing.

# How versions work

- Each stored value has a number. The one from the constructor has the number 1, the first `store` has 2, and so on. `version` is this number.
- So a reader can also calculate how many values they have missed.

# The rules

- `version` and `value` always belong together.
- `load_if_new` only sees complete values. While the writer is storing the next one, that one does not count yet.
- `store` still never waits, and it does not know how many readers there are.
- `load` works as before.

# Example

```
LatestValue<int> screen(10);
std::uint64_t version = 0;
int value = 0;
screen.load_if_new(version, value)   -> true    // 10, version 1
screen.load_if_new(version, value)   -> false
screen.store(20);
screen.store(20);
screen.load_if_new(version, value)   -> true    // 20, version 3
```

# What I will ask

The reader has nothing else to do. Should it ask in an endless loop, or how else can it wait?
