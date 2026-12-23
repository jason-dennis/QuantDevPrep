# The story

On Sunday, there is always at least one visitor in the room. New ones come in before the others have left, and the cleaner waits the whole day. So we change the rule: when a cleaner is waiting, new visitors have to wait too. But then, with many cleaners, the visitors could wait forever. We need a rule that is fair for both.

# What changes

The methods stay the same. Only the question who may enter gets new rules:

- A visitor can enter immediately if no cleaner is inside and no cleaner is waiting. Otherwise, the visitor waits.
- When a cleaner leaves, all visitors who are waiting at this moment enter together, before any other cleaner.
- If no visitor is waiting when a cleaner leaves, the next cleaner enters, if there is one.
- When the last visitor leaves, a cleaner who is waiting enters.

So if both are always waiting, the room changes between one cleaner and a group of visitors.

# The rules

- Visitors who arrive after the cleaner has left, but while other cleaners are waiting, do not belong to the group. They wait for the next one.
- The order between several waiting cleaners does not matter.
- No thread is woken up if it certainly has to keep waiting.
- Everything from stage 1 is still true.

# Example

```
time   what happens
  1    visitor A enters
  2    cleaner C1 wants to enter   waits
  3    visitor B wants to enter    waits, because C1 waits
  4    cleaner C2 wants to enter   waits
  5    A leaves                    C1 is inside
  6    C1 leaves                   B is inside, not C2
  7    visitor D wants to enter    waits, because C2 waits
  8    B leaves                    C2 is inside
  9    C2 leaves                   D is inside
```

# What I will ask

- A visitor who is already inside calls `enter_visitor` a second time. What can happen now that could not happen in stage 1?
- A cleaner leaves and wakes all waiting visitors. Before they run, another cleaner arrives. Why must this cleaner not be faster?
