Once per tick we go through all live objects. With gaps between them, the processor loads memory for nothing. The live objects should lie next to each other.

# What I need

- `values()` returns a `std::span<T>` over all live objects, without gaps. The order is not important.
- `erase` still takes constant time, and all handles to other objects stay valid.
- `reserve(count)` prepares the map. Until there are more than `count` objects, inserting does not move the existing ones.

# Example

```
a = insert(10); b = insert(20); c = insert(30);
erase(a);
values()   -> 20 and 30 in any order
*get(c)    -> 30
```

If your solution for stage 1 already works like this, you are lucky, or you planned ahead.
