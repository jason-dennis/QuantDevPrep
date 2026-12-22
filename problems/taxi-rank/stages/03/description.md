# The story

Some passengers want to go to the next city. Such a long trip takes up to one hour. A driver does not accept it if the shift ends too soon.

# What to build

```
enum class Trip { Short, Long };

std::optional<std::string> depart(
    Seconds now, Trip trip = Trip::Short);
```

- `trip` says what kind of trip the passengers want. Without the second argument, it is a short one, and `depart` works exactly as before.
- The result is the plate of the taxi that leaves, or `nullopt` if there is no suitable one.

A taxi is suitable for a long trip if its shift ends at `now + 3600` or later. For a short trip, every waiting taxi is suitable.

# How a taxi for a long trip is chosen

- First, everything from stage 2: taxis whose shift is over are gone, and the others move up.
- Look at the front lane. If it has suitable taxis, take the one of them whose shift ends first. So the taxis with even more time stay for later.
- If it has none, look at the second lane, then at the third, and so on. In the first lane with a suitable taxi, take the suitable one whose shift ends first.
- A taxi that is not in the front lane first has to get there: it changes places with the taxi in the front lane whose shift ends first. Then it leaves from the front lane.
- After that, the others move up as always.
- If no lane has a suitable taxi, the result is `nullopt`. Then nobody changes places.

# The rules

- If two shifts end at the same time, the smaller plate counts as the one that ends first, as before.
- There can be 200,000 taxis in one lane and only a few suitable ones. Do not search through the lane.

# Example

The lanes have 1 and 2 places. The shifts end at A 1,000, B 9,000 and C 5,000.

```
lanes(0)               -> {A}, {C, B}
depart(0, Trip::Long)  -> "C"
lanes(0)               -> {B}, {A}
```

A only has 1,000 seconds left, so the front lane has no suitable taxi. In the second lane, both are suitable, and the shift of C ends first. C changes places with A and leaves. Now the front lane is empty, and in the second lane are A and B. B moves up, because its shift ends last.

# What I will ask

Is it a good idea that the taxis with the most time left move up? Which rule would you suggest?
