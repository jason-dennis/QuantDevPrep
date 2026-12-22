Write the class `Garage`. It knows all parking spots, chooses a spot for every vehicle that arrives, and frees it when the vehicle leaves.

A garage has several levels. Each level has small, medium and large spots.

- A motorcycle fits every spot.
- A car needs a medium or a large spot.
- A truck needs a large spot.

# What to build

- `Garage(levels)` gets one `LevelPlan` per level, with the number of spots of each size. The first plan is level 0, the next one level 1, and so on. The list can be empty.
- `park(plate, vehicle)` chooses a free spot and returns a ticket. `plate` is the text on the licence plate and identifies the vehicle. It returns `nullopt` and changes nothing if no spot fits, or if a vehicle with this plate is already inside.
- `leave(ticket_id)` frees the spot of this ticket and returns `true`. After that, the same plate can park again. It returns `false` and changes nothing if the ticket does not exist or was already used to leave.
- `free_spots(size)` is the number of free spots of exactly this size, over all levels.

# The ticket

- `id`: the first ticket has the id 1, the next one 2, and so on. Ids are never used again. A refused `park` does not use up an id.
- `level`: the level of the spot.
- `size`: the size of the spot, not of the vehicle.
- `number`: the number of the spot. On every level, each size is counted on its own from 0. So level 0 can have a small spot 0 and a medium spot 0.

# Which spot?

Compare the free spots that fit in this order:

- The smallest size first, on any level. A car goes to a medium spot on level 5 before it takes a large spot on level 0.
- Among those, the lowest level.
- Among those, the lowest number.

# Example

```
// level 0, then level 1
Garage g({{.small = 1, .medium = 1, .large = 0},
          {.small = 0, .medium = 0, .large = 1}});

g.park("CJ-01", Vehicle::Motorcycle)
    -> level 0, Small, number 0
g.park("CJ-02", Vehicle::Motorcycle)
    -> level 0, Medium, number 0
       (no small spot is left)
g.park("CJ-03", Vehicle::Car)
    -> level 1, Large, number 0
       (no medium spot is left)
g.park("CJ-04", Vehicle::Car)
    -> nullopt
       (nothing fits)
```

# Speed

A garage can have 100,000 spots and is often nearly full. So `park` must not search through all spots.
