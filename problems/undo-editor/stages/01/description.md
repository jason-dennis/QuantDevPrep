# The story

Every text editor has a cursor, a position between two characters. What you type appears there, and the backspace key removes what is before it. We build this core without any window or keyboard.

# What to build

Write the class `Editor`. A new editor has an empty text, and the cursor is at position 0.

A position is the number of characters before the cursor. So 0 is the beginning, and the length of the text is the end.

- `type(text)` inserts `text` at the cursor. After that, the cursor is directly behind the inserted text. If `text` is empty, nothing changes.
- `erase(count)` removes the last `count` characters before the cursor, like pressing backspace `count` times. If there are fewer characters before the cursor, it removes all of them. The cursor is then where the removed text began. It returns how many characters were removed.
- `move_to(position)` moves the cursor to a position. If this is behind the end of the text, the cursor goes to the end. It returns the new position.
- `text()` returns the whole text.
- `cursor()` returns the position of the cursor.

# The rules

- The text has only ASCII characters, so one character is one byte. A line break is an ordinary character.
- The part of the text behind the cursor never changes, it only moves.

# Example

The `|` shows the cursor. It is not a part of the text.

```
Editor e;
e.type("hello world");    // hello world|
e.move_to(5)      -> 5    // hello| world
e.type(",");              // hello,| world
e.erase(3)        -> 3    // hel| world
e.move_to(99)     -> 9    // hel world|
e.move_to(2);             // he|l world
e.erase(10)       -> 2    // |l world
```

# What I will ask

The text has 100 MB, and the user types in the middle. What is slow, and which data structure helps?
