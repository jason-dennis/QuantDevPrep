# The story

Everybody makes mistakes. With undo, the last change is taken back, then the one before it, and so on. With redo, the user can go forward again if they went back too far.

# What to build

Add two methods:

- `bool undo()` takes back the last change that is still there. It returns `true`, or `false` if there is nothing to take back. Then nothing happens.
- `bool redo()` repeats the last change that was taken back. It returns `true`, or `false` if there is none.

# What is a change?

- Each call of `type` with a text that is not empty is one change.
- Each call of `erase` that removed at least one character is one change.
- `move_to` is not a change, and neither are calls that did nothing. They do not affect undo and redo in any way.

# The rules

- After `undo`, the text is exactly the same as before the change. The cursor is where it was directly before the change happened.
- After `redo`, the text and the cursor are the same as directly after the change.
- As soon as there is a new change after an undo, the changes that were taken back are lost. Then `redo` returns `false`.
- There is no limit for the number of undos.
- Do not store the whole text for each change. One test has a text with 1,000,000 characters and makes 20,000 small changes.

# Example

```
e.type("ab");      // ab|
e.type("cd");      // abcd|
e.move_to(1);      // a|bcd
e.erase(1);        // |bcd
e.undo()  -> true  // a|bcd
e.undo()  -> true  // ab|
e.redo()  -> true  // abcd|
e.type("x");       // abcdx|
e.redo()  -> false
```

After the second undo, the cursor is at position 2. It was there before "cd" was typed.

# What I will ask

- What do you store for one change, so that you can go in both directions?
- The program has several documents. How would you add a command that affects all of them at once?
