# The story

Now we want to put variants into a `std::vector` and copy whole lists of messages. The most difficult part is an assignment between different types: the old value must be destroyed, and the new one must be created in the same space. What if this fails in the middle?

# What to build

- The copy constructor and the move constructor. The new variant has the same type inside, and the value is created from the other one.
- The copy assignment and the move assignment.

# How the assignment works

- If both have the same type inside, the value is assigned. It is not destroyed and created again.
- Otherwise, the old value is destroyed, and a new one of the other type is created.

# When something throws

- The move constructor of every type is `noexcept`. You can rely on that.
- Copy constructors and all other constructors can throw. If this happens in an assignment between different types, or in `emplace`, the variant still has its old value, unchanged. So first create the new value, and destroy the old one only when nothing can go wrong any more.
- If the assignment of a value of the same type throws, the variant keeps this type, and the value is in the state in which the assignment left it.

# The rules

- After moving, the source has the same type inside as before, with a value that was moved.
- Both move operations are `noexcept` if this is true for all types.
- Assigning a variant to itself changes nothing, if this is true for the types.
- `v = value;` works for each of the types.
- Copying a variant only has to compile if all types can be copied and somebody really does it. A variant with a `std::unique_ptr` can be moved.

# Example

```
Variant<int, std::string> a(std::string("hi")), b(5);
b = a;                    // destroys the 5
get<std::string>(b)       -> "hi"
a = 7;
a.index()                 -> 0
```

# What I will ask

- `std::variant` can be "valueless by exception". When does this happen, and why not with our rules?
- What would you do if a move constructor could throw?
