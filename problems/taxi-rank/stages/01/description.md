# The story

At the airport, taxis wait in lanes. The lanes are one behind the other: the front lane is directly at the exit, then comes the second lane, and so on. Every lane has a fixed number of places. Passengers get into a taxi in the front lane. When it leaves, a taxi from the next lane takes its place, then one from the lane behind that, and so on. This is called moving up.

Every taxi has a plate, the text on its sign, which identifies it. Every driver has a time when the shift ends.

# What to build

All times are whole seconds.

- `TaxiRank(places)` creates the lanes, and all of them are empty. `places[0]` is the number of places in the front lane, `places[1]` is for the second lane, and so on. Every lane has at least one place.
- `arrive(now, plate, shift_end)` is called when a taxi arrives. `now` is the current time, `plate` is its plate, and `shift_end` is the time when the shift of its driver ends. The taxi goes into the first lane, seen from the front, that has a free place. The result is `true`. It is `false`, and nothing changes, if there is no free place, if a taxi with the same plate is already waiting, or if `shift_end` is not later than `now`.
- `depart(now)` is called when passengers want a taxi. It chooses the next taxi, removes it, lets the others move up, and returns the plate. If no taxi is waiting, it returns `nullopt`.
- `lanes(now)` returns the plates in every lane, starting with the front lane. In each lane, the taxi whose shift ends first comes first. Empty lanes are in the result as empty lists.

In this stage, `now` is never as late as the end of a shift of a waiting taxi. You need the times only to compare the taxis.

# The rules

- Which taxi leaves? In the front lane, the one whose shift ends first.
- How do the others move up? Go through the lanes from front to back. While a lane has a free place and there is a taxi in any lane behind it, one taxi moves into this lane. It comes from the nearest lane behind it that is not empty. In that lane, it is the taxi whose shift ends last.
- If two shifts end at the same time, the plates are compared as texts. The smaller plate counts as the shift that ends first.
- A taxi that has left can arrive again.

There can be more than 100,000 taxis, so do not search through a whole lane.

# Example

The lanes have 1, 2 and 2 places.

```
arrive(0, "A", 100)  -> true
arrive(0, "B", 300)  -> true
arrive(0, "C", 200)  -> true
arrive(0, "D", 400)  -> true
lanes(0)             -> {A}, {C, B}, {D}
depart(1)            -> "A"
lanes(1)             -> {B}, {C, D}, {}
```

When A has left, B moves to the front, because in the second lane its shift ends last. Now the second lane has a free place, and D moves into it.

# What I will ask

- After every call, there is a simple rule about free places. What is it, and how does it make `arrive` easier?
- What does one departure cost with many lanes and many taxis?
