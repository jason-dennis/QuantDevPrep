At the entrance there is a sign for each spot size that says "free" or "full". Later there will also be a mobile app and a statistics service. `Garage` should not know about any of them. Instead, it calls functions that others have registered. We call them listeners.

# What to build

Add one method to `Garage`:

```
void on_availability(
    std::function<void(SpotSize, bool available)>
        listener)
```

It registers a listener. The garage calls it when a size changes between "free" and "full":

- With `false` when the last free spot of this size, over all levels, was taken.
- With `true` when all spots of this size were taken and one of them became free again.
- In all other cases, nobody is called. A `park`, `leave` or `checkout` that fails calls nobody.

# The rules

- `SpotSize` is the size of the spot, not of the vehicle. A motorcycle on the last large spot reports `Large`.
- `leave` and `checkout` both report freed spots.
- There can be several listeners. All of them are called, in the order in which they were registered.
- Registering a listener does not call it, even if a size is already full.
- When a listener is called, the change is complete. If it calls `free_spots`, it gets the new number.
- A listener may also call `park`, `leave` or `checkout`. For example, it may park a waiting vehicle on the spot that has just become free, even if it has the same plate as the one that has just left. Such a call must work normally.
- Listeners do not register other listeners while they are being called.

# Example

A garage has two medium spots and nothing else:

```
park A    nobody is called, one spot is left
park B    listener(Medium, false)
A leaves  listener(Medium, true)
B leaves  nobody is called, it was already free
```
