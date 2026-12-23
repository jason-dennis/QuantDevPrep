# The story

An exchange sends a message for everything that happens. The messages have numbers: 1, 2, 3 and so on. They come over a network connection that is fast, but not reliable. A message can get lost, it can come twice, and message 8 can be there before message 7. Our trading strategies cannot work with that. They need every message exactly once and in the right order.

# What to build

Write the class `FeedRecovery`. The type `Range` is already in the file. It stands for all numbers from `first` to `last`, both included.

- `FeedRecovery(on_message)` creates an object that waits for message 1. `on_message` is a function that gets the number and the text of a message. We say that a message is delivered when this function is called.
- `receive(number, message)` is called for everything that comes from the network. `number` is the number of the message, at least 1, and `message` is its text.
- `missing()` returns all numbers that we know are missing, as a list of ranges in rising order. A number is missing if we did not receive it, but received a larger one.

# The rules

- Every message is delivered exactly once, and always in the order of the numbers. Before message 5 is delivered, the messages 1 to 4 must have been delivered.
- A message is delivered as soon as possible. If the next one that we need comes in, it is delivered during this call of `receive`, and directly after it all the following ones that were already waiting.
- A message that comes too early is stored until its turn.
- A message that was already delivered or is already stored is ignored. The first text counts.
- The ranges in `missing()` are as long as possible: two of them never touch each other.
- `missing()` does not include numbers behind the largest one that we received. We cannot know about them.
- `on_message` never calls a method of the same object.

# Example

```
receive(1, "a")   delivers 1
receive(4, "d")
receive(2, "b")   delivers 2
receive(7, "g")
missing()         -> {3, 3}, {5, 6}
receive(3, "c")   delivers 3, 4
receive(3, "x")   ignored
missing()         -> {5, 6}
```

# What I will ask

- What would you use for the stored messages if speed is very important and gaps are always short?
- How long would you wait for a missing message in a real trading system?
