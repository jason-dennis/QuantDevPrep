# The story

Children learn programming with a small robot. They write a script with one command per line, and the robot runs it. You write the program that reads and runs such a script. This is called an interpreter.

# What to build

- `run(program)` runs a script. `program` is a text with one command per line. It returns a list with everything that the robot has said, one text for each `say`.

# The language

The robot remembers whole numbers under names. A name has letters, digits and `_`, and does not begin with a digit. A VALUE is either a number, such as `5` or `-12`, or a name. Then it means the number that is stored under this name.

- `set NAME VALUE` stores a number under a name.
- `add NAME VALUE` adds a number to the one that is stored under this name.
- `sub NAME VALUE` subtracts a number from it.
- `mul NAME VALUE` multiplies it by a number.
- `say VALUE VALUE ...` says all these numbers with one space between them. There can be any number of values. Without any, the robot says an empty text.

# The rules

- Words are separated by one or more spaces. There can be spaces at the beginning and at the end of a line.
- Everything from a `#` to the end of the line is a comment. Empty lines and lines with only a comment do nothing.
- Every script is correct in this stage. A name is only used after a number was stored under it.
- Numbers can become as large as in Python.

# Example

```
set x 5
set y x      # y is 5 now
mul x -3
add y 1
say x y 7
```

The robot says `"-15 6 7"`.

# What I will ask

How would you add a new command? How many places in your code have to change?
