# The story

In a real program, `type` is called for every single key. If you type "hello", you do not want to press undo five times. And some commands, such as "replace all", make hundreds of changes, but for the user this is one step.

# What to build

First, typing that belongs together becomes one step. Second, there are two new methods:

- `void begin_group()` begins a group. All changes until the matching `end_group()` are one step.
- `void end_group()` ends it. It throws `std::logic_error` if no group is open.

`undo` and `redo` now work on whole steps. A step can have one or many changes.

# When does typing belong together?

If `type` is called several times in a row while no group is open, all these calls together are one step.

Every call of `move_to`, `undo`, `redo`, `begin_group` or `end_group` in between ends the row, also if it changes nothing. A call of `erase` ends it only if it removed something. Calls of `text()`, `cursor()` and `type("")` do not end it.

Each `erase` is still a step of its own.

# How groups work

- Groups can be inside each other. Only the outermost one counts, so everything in it is one step.
- A group without any change is no step at all.
- While a group is open, `undo` and `redo` return `false` and do nothing.
- As before, the first new change removes everything that could be repeated. A group without a change does not.

# What undo does with a step

It takes back the changes of the step from the last one to the first one. Then the cursor is where it was directly before the first change. `redo` repeats them from the first to the last, and the cursor is where it was directly after the last change.

# Example

```
e.type("h"); e.type("i");
e.undo()  -> true      // the text is empty
e.redo()  -> true      // hi|

e.begin_group();
e.move_to(0);
e.type("oh ");
e.move_to(5);
e.type("!");
e.end_group();         // oh hi!|
e.undo()  -> true      // |hi
```

After the last undo, the cursor is before the `h`, because it was there directly before the first change of the group.

# What I will ask

An exception is thrown between `begin_group` and `end_group`. How can you make sure that the group is closed anyway?
