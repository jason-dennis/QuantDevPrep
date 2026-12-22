A garage has several levels, and each level has small, medium and large spots. A motorcycle fits every spot, a car needs medium or large, and a truck needs large.

# What I need

- `park(plate, vehicle)` assigns a spot and returns a ticket, or `nullopt` if nothing fits.
- Do not waste large spots: use the smallest size that fits and still has a free spot. Among those, take the lowest level, then the lowest number.
- The same plate cannot be inside twice. A second `park` returns `nullopt`.
- `leave(ticket_id)` frees the spot. It returns `false` for a ticket that is unknown or already used.
- `free_spots(size)` returns how many spots of this size are free in the whole garage.

# Example

```
Garage g({{.small = 1, .medium = 1, .large = 0},
          {.small = 0, .medium = 0, .large = 1}});
g.park("CJ-01", Vehicle::Motorcycle)  -> level 0, Small, number 0
g.park("CJ-02", Vehicle::Motorcycle)  -> level 0, Medium, number 0
g.park("CJ-03", Vehicle::Car)         -> level 1, Large, number 0
g.park("CJ-04", Vehicle::Car)         -> nullopt
```

# You may assume

- Ticket ids start at 1 and are never reused.
- A garage can have 100,000 spots and is often nearly full, so do not search all spots for every vehicle.
