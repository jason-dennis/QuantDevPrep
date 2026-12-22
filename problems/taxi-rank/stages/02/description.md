# The story

Now the drivers really go home. When the shift is over, the taxi is simply gone. Nobody presses a button, and no method is called at that moment.

# What to build

The methods are the same as in stage 1. But at the beginning of `arrive`, `depart` and `lanes`, before anything else, you first have to find out what has happened since the last call:

- All taxis whose `shift_end` is equal to `now` or earlier are gone, in all lanes. Their places are free, and their plates can be used again.
- After that, the remaining taxis move up by the rule from stage 1.

Only then does the method do its own work.

# The rules

- `now` never gets smaller from one call to the next. It can stay the same, and it can jump far ahead.
- Several taxis can be gone at once, in different lanes. A whole lane can be empty.
- First remove all taxis that are gone, and only then let the others move up.
- Do not look at every waiting taxi in every call. The tests have 200,000 arrivals.

# Example

The lanes have 1, 2 and 2 places, and the taxis arrive as in stage 1:

```
lanes(0)               -> {A}, {C, B}, {D}
lanes(250)             -> {B}, {D}, {}
arrive(250, "A", 900)  -> true
lanes(250)             -> {B}, {D, A}, {}
lanes(300)             -> {A}, {D}, {}
```

At time 250, the shifts of A (100) and C (200) are over. B moves to the front, and D moves to the second lane. At time 300, the shift of B is over too. A moves to the front, because its shift ends later than the one of D.

# What I will ask

- Why is it enough to look at the clock only when somebody calls a method?
- How do you find the taxis that are gone without looking at all of them?
