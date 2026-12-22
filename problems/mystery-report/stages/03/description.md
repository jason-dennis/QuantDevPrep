# The story

The clients do not want to wait until the evening any more. The prices come in one after the other during the day, and after each of them, we want to know everything that is new.

# What to build

Write the class `WaitTracker`:

```
class WaitTracker {
public:
    struct Finished {
        std::size_t index;
        int steps;

        bool operator==(const Finished&) const = default;
    };

    std::vector<Finished> add(int price);
    int longest() const;
    std::size_t waiting() const;
};
```

- `add(price)` takes the next price. A new tracker has no prices, and the first one gets the index 0, the next one 1, and so on. An earlier price is finished as soon as a higher one comes. `add` returns all prices that are finished because of this new one.
- In a `Finished`, `index` is the index of the finished price, and `steps` is how many positions later the new price came. This is the same number as in `waits`.
- `longest()` returns the largest `steps` of all prices that are finished so far, or -1 if there is none. This is always the same as `report` for all prices so far.
- `waiting()` returns how many prices are not finished yet. The newest price is always one of them.

`waits` and `report` still work as before.

# The rules

- In the result of `add`, the price with the largest index comes first.
- Equal prices do not finish each other.
- One million calls of `add` take less than a second in total. A single call may be slower than the others.
- The idea for finding the next higher price should exist only once in your code.

# Example

```
WaitTracker t;
t.longest()  -> -1
t.add(5)     -> {}
t.add(1)     -> {}
t.waiting()  -> 2
t.add(2)     -> {index 1, steps 1}
t.longest()  -> 1
t.add(9)     -> {index 2, steps 1}, {index 0, steps 3}
t.longest()  -> 3
t.waiting()  -> 1
```

# What I will ask

- A single `add` can be slow. Why is that no problem for the total time, and when would it be one anyway?
- Which prices do you have to remember, and which can you forget?
