At the entrance there is a sign for each spot size that says "free" or "full". Later there will be a mobile app and a statistics service, and `Garage` should not know about any of them.

# What I need

```
void on_availability(std::function<void(SpotSize, bool available)> listener)
```

- Listeners are called with `false` when the last free spot of a size is taken, and with `true` when the first one becomes free again. In all other cases nobody is called.
- There can be several listeners. They are called in the order in which they were added.
- Registering a listener does not call it.
- A listener may ask the garage questions, such as `free_spots`, and has to get the new state.
