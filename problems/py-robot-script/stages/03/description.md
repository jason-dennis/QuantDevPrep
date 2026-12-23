# The story

The scripts become longer, and the children make mistakes. "Something is wrong" does not help them. They need the number of the line. They also want to use the same part of a script in several places.

# What to build

- `run(program, max_steps=1_000_000, max_depth=1_000)`. `max_depth` is explained below.
- `ScriptError` is a new exception class. Its attribute `line` is the number of the line with the mistake. The first line of the text is 1, and empty lines and comments count too. The message is your choice.

# The new commands

- `call NAME` jumps to a mark and remembers where it came from.
- `back` continues directly after the last `call` that was not finished yet.

Calls can be inside each other, also a part that calls itself. All numbers are shared, there are no separate names for each call. At most `max_depth` calls can be open at the same time.

# Mistakes that are found before the first step

They are found even if the robot would never come to this line. If there are several, `line` is the number of the first line that has one.

- The command is not known, or it has the wrong number of words after it.
- A name is not allowed. This is about the first word after `set`, `add`, `sub`, `mul` and `mark`. It must begin with a letter or `_` and contain only letters, digits and `_`, all of them ASCII.
- A VALUE is neither a number nor an allowed name. A number has one or more digits and maybe one `-` before them.
- The comparison is not one of the four.
- A mark has the same name as an earlier mark.

Only if there is no such mistake in the whole script, look for this one:

- `jump`, `jumpif` or `call` uses a mark that does not exist.

# Mistakes that are found while the script is running

- A name is used before a number was stored under it. This is also true for the first word of `add`, `sub` and `mul`.
- `back` without an open call.
- A `call` when `max_depth` calls are already open.

# The rules

- If a mistake is found while the script is running, everything that the robot has said is lost. Only the exception counts.
- `call` and `back` are steps like all other commands. If the robot has already used all its steps, `TooManySteps` comes first.

# Example

```
set x 3
call double
call double
say x
stop
mark double
mul x 2
back
```

The robot says `"12"`.

```
say 1

ad x 5
```

This raises `ScriptError` with `line` 3.

# What I will ask

- Now every call should have its own numbers. What do you have to change?
- Which of the mistakes could you also find before the first step, if you tried harder?
