# The story

Between the kitchen and the restaurant, there is a counter. Cooks put finished dishes on it, and waiters take them away. If the counter is full, a cook has to wait. If it is empty, a waiter has to wait. There can be several cooks and several waiters.

In a program, this connects threads that produce work with threads that do the work. The limit is important: without it, a fast producer would fill the whole memory.

# What to build

Write the class template `KitchenPass<T>`. `T` is the type of a dish. It can be moved, but maybe not copied.

- `KitchenPass(capacity)` creates an empty counter with room for `capacity` dishes. It is at least 1.
- `push(dish)` waits until there is room, and then puts the dish on the counter.
- `pop()` waits until there is a dish, takes the oldest one and returns it.
- `size()` returns how many dishes are on the counter now.

# The rules

- All methods can be called by any number of threads at the same time.
- There are never more than `capacity` dishes on the counter.
- Dishes leave the counter in the order in which they came.
- A thread that waits must sleep and not ask again and again.
- Nobody waits longer than necessary: if there is a dish and a waiter is waiting, the waiter gets it. The same is true for room and cooks.

# Example

```
KitchenPass<std::string> pass(2);
cook:    push("soup")
cook:    push("fish")
cook:    push("cake")     waits
waiter:  pop()  -> "soup"
                          now the cook puts "cake" there
waiter:  pop()  -> "fish"
```

# What I will ask

- One condition variable for all threads would be enough. Why are two better?
- Why is the condition checked again after a thread wakes up?
