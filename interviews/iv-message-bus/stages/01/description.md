# The story

In a trading program, the part that receives prices should not know who needs them. So there is a bus. Whoever is interested in a topic, such as "prices", leaves a function there. Whoever has news sends it to the topic, and the bus calls all these functions.

# What to build

Write the class `Bus`. In this stage, there is only one thread.

- `subscribe(topic, handler)` leaves a function for this topic and returns a new id. The same function can be left several times. No id is ever used twice.
- `unsubscribe(id)` removes it. It returns `false` if there is no such id.
- `publish(topic, message)` calls all functions of this topic with the message, in the order in which they came. It returns how many were called.

# The difficult part

A handler may use the bus itself while it is called:

- It may unsubscribe itself, or others. A handler that was unsubscribed is not called any more, not even in the `publish` that is running now.
- It may subscribe new ones. They get only messages that are published after that.
- It may publish something, also to the same topic.

# Example

```
Bus bus;
int a = bus.subscribe("prices", print);
int b = bus.subscribe("prices", print);
bus.publish("prices", "10")    -> 2
bus.publish("news", "hello")   -> 0
bus.unsubscribe(a)             -> true
bus.unsubscribe(a)             -> false
bus.publish("prices", "11")    -> 1
```

# What I will ask

- What happens in the simplest solution if a handler removes itself while you go through the list?
