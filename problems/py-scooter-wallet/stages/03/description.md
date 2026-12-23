# The story

At the beginning of a ride, nobody knows how much it will cost. So the company reserves some money. At the end, the customer pays the real price, and the rest is free again. If somebody forgets to end the ride, they get the reserved money back after an hour.

# What to build

- `start_ride(time, name, amount)` reserves `amount` cents, larger than 0. The balance falls by this amount at once. It returns the name of the ride: `"ride1"` for the first ride of all customers together, `"ride2"` for the next one, and so on. If there is no such account or not enough money, it returns `None`, and no number is used up.
- `end_ride(time, name, ride, price)` ends a ride. `price` is the real price in cents, at least 0. The reserved money minus the price goes back to the account. It returns the new balance.

`end_ride` returns `None` and changes nothing if

- this ride does not exist, or it is already over, or
- it belongs to another customer, or
- the price is larger than the reserved amount.

# When a ride takes too long

- A ride that began at the time t is over at t + 60 by itself. All the reserved money goes back to the account. From this moment on, the ride cannot be ended any more.
- This happens before everything else that is called with the time t + 60 or later. So at t + 60, the customer can already use this money.

# The rules

- For `top`, only the price at the end of a ride counts, not the reserved amount. If a ride is over by itself, nothing counts.
- Everything from the stages 1 and 2 is still true.

# Example

```
w.open(0, "ann"); w.add(0, "ann", 1000)
w.start_ride(10, "ann", 600)          -> "ride1"
w.pay(11, "ann", 500)                 -> None      // only 400 are free
w.end_ride(30, "ann", "ride1", 250)   -> 750
w.start_ride(40, "ann", 700)          -> "ride2"
w.pay(99, "ann", 100)                 -> None
w.pay(100, "ann", 100)                -> 650
w.end_ride(100, "ann", "ride2", 5)    -> None
```

# What I will ask

- Nothing happens in your program at the time t + 60. Why is the result still right?
- Now each ride has its own time limit. What do you have to change?
