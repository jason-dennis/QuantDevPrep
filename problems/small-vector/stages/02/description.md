Now it has to behave like a normal value.

# What I need

- Copy constructor, move constructor and both assignments. A copy is independent.
- Moving a vector that is on the heap takes over its memory. No element is moved or copied.
- Moving a vector that is inline moves the elements one by one. Nothing else is possible, and I would like to hear why.
- After a move, the source is empty, inline and can be used again.
- Assigning a vector to itself changes nothing.
- The move operations are `noexcept` if moving a `T` is.
- If copying an element throws, nothing leaks. For an assignment, the target keeps its old content.
