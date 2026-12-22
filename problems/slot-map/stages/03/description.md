We store millions of handles in messages, and 8 bytes are too much. Four bytes must be enough: 24 bits for the index and 8 bits for the generation.

# What I need

- `sizeof(Handle) == 4`. It can still be default-constructed, copied and compared with `==`.
- Everything from the earlier stages still works, and one thing is not negotiable: an old handle must never become valid again. With 8 bits, the generation of a busy slot is used up after a few hundred objects.
- If no index is left, `insert` throws `std::length_error`.

Think about what happens to a slot when its numbers are used up. I do not mind if we lose a little memory.
