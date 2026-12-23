# The story

A museum has a room with a famous painting. Visitors only look, so any number of them can be inside at the same time. But when the room is cleaned, nobody else may be there, neither visitors nor another cleaner.

In a program, the room is some shared data. Visitors are threads that only read it. Cleaners are threads that change it.

# What to build

Write the class `MuseumRoom`. Every person is a thread.

- `enter_visitor()` waits as long as a cleaner is inside. Then the visitor is inside, and the method returns.
- `leave_visitor()` is called by a visitor who is inside. Then they are outside.
- `enter_cleaner()` waits until the room is empty: no visitors and no other cleaner. Then the cleaner is inside, and the method returns.
- `leave_cleaner()` is called by the cleaner who is inside. Then they are outside.

# The rules

- There are never a cleaner and somebody else in the room at the same time.
- Visitors do not wait for each other. If there are only visitors, all of them can be inside together.
- A thread that waits must sleep. It must not ask again and again in a loop.
- What a cleaner has changed is visible to everybody who enters after that.
- Use only `std::mutex` and `std::condition_variable`, not `std::shared_mutex`. That would be this class already.

# Example

```
time   what happens
  1    visitor A enters
  2    visitor B enters           both are inside
  3    cleaner C wants to enter   waits
  4    A leaves                   C still waits
  5    B leaves                   C is inside
  6    visitor D wants to enter   waits
  7    C leaves                   D is inside
```

# What I will ask

- When is such a lock faster than a normal `std::mutex`, and when is it slower?
- Who do you have to wake up in each of the four methods?
