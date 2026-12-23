# The story

Not everybody has endless patience. A visitor leaves the queue after ten minutes, and a cleaner goes to another room first. That sounds easy, but it is the most dangerous part: if a cleaner gives up, there may be visitors who only waited because of this cleaner. Somebody has to let them in.

# What to build

- `bool enter_visitor_for(std::chrono::nanoseconds patience)` is like `enter_visitor`, but waits for at most this time. It returns `true` if the visitor is inside, and `false` if they gave up. Then they are not inside, and everything is as if they had never come.
- `bool enter_cleaner_for(std::chrono::nanoseconds patience)` is the same for a cleaner.

# The rules

- With a patience of 0 or less, the method does not wait. It returns `true` only if the person can enter immediately.
- A very long patience, such as `std::chrono::nanoseconds::max()`, must work too.
- If a cleaner gives up, no cleaner is inside, and no other cleaner is waiting, then all waiting visitors enter immediately. This is also true if there are other visitors in the room.
- If a visitor gives up, they do not belong to the next group any more. If the room is let to a group, nobody may be counted who is not there.
- No wake-up is lost. If somebody can enter by the rules of stage 2, they do so, no matter who has given up before.
- `enter_visitor` and `enter_cleaner` still wait without any limit.

# Example

```
time   what happens
  1    visitor A enters
  2    cleaner C wants to enter, patience 10
  3    visitor B wants to enter     waits, because C waits
 12    C gives up                   B is inside, together with A
```

# What I will ask

- Exactly at the moment when a visitor gives up, a cleaner leaves and lets the group in. Is the visitor inside or not? Why is there no third possibility?
- Which test would you write for a wake-up that is lost?
