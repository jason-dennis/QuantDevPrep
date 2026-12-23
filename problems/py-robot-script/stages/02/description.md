# The story

Without loops, a script is boring. So the robot gets marks. A mark is a name for a place in the script, and other commands can jump to it. But now a child can write a script that never ends, and our program must not hang.

# What to build

- `run(program, max_steps=1_000_000)` runs a script, but at most `max_steps` commands. If the script is not over then, it raises `TooManySteps`.
- `TooManySteps` is a new exception class in your file.

# The new commands

- `mark NAME` gives a name to this place. When the robot comes to this line, nothing happens.
- `jump NAME` continues at the mark with this name. It can be before or after this line.
- `jumpif VALUE COMPARE VALUE NAME` jumps only if the comparison is true. `COMPARE` is one of `<`, `>`, `==`, `!=`. Otherwise, the script continues with the next line.
- `stop` ends the script.

# The rules

- Names of marks and names of numbers are independent. The same word can be both.
- Every command that is run is one step, also `mark` and `stop`. Empty lines and comments are not commands.
- If the script needs exactly `max_steps` steps, everything is fine.
- Every script is still correct: each mark exists exactly once.
- 1,000,000 steps take less than a few seconds. So do not split the same line again each time.

# Example

```
set n 3
mark again
say n
sub n 1
jumpif n > 0 again
say 100
```

The robot says `"3"`, `"2"`, `"1"` and `"100"`. This takes 14 steps: 1 + 3 * 4 + 1.

# What I will ask

- Can you write a program that decides for every script whether it ends?
- What would you do to make the interpreter ten times faster?
