# The story

Many strategies in your company send orders through one connection, and the exchange accepts only 20 messages per second. Whoever sends more is disconnected. Most of the time, this is enough. But when the market moves, everybody wants something at the same moment. Your program sits before the exchange and decides what is sent.

# What is already there

`market.h` has the struct `Request` and the numbers `kBudget` = 20 and `kWindow` = 1,000 milliseconds. A `Request` has:

- `id`: 0, 1, 2, and so on
- `kind`: `Kind::New` for a new order, or `Kind::Cancel` if an order is not wanted any more
- `order`: for a cancel, the id of the new order that it belongs to. Otherwise -1
- `value`: what it is worth if you send it at once
- `patience`: how fast it loses its value, in milliseconds. After this time, 37 percent is left, and after the same time again, 37 percent of that

# What to build

Write the class `Strategy`. A new object is created for each day. A day has ten minutes.

- `on_request(request, now)` is called for each new request. `now` is the time in milliseconds.
- `next(now, free)` is called in each millisecond in which you may send something. `free` is how many messages are allowed at this moment, from 1 to 20. It returns the id of the request that is sent, or `kNothing`. After an id, it is called again, until nothing is free or you return `kNothing`.

# The limit

In any 1,000 milliseconds, at most 20 messages are sent. The market takes care of this. If you use all 20 at once, you can send nothing for a second.

# The rules

- Each request can be sent only once. A second time ends the run without points.
- If you send a new order that was cancelled in the meantime, you lose its full value.
- If you send a cancel, but the order was never sent, you win nothing, and the message is wasted.
- A cancel is worth more than its order, because an order that nobody wants is dangerous.

# The result

Everything that you have won minus what you have lost, divided by the number of all requests.

# Points

- 0 points: who comes first is sent first.
- 100 points: a strategy that chooses by value and keeps something back. You can get more.

# What I will ask

- An order was not sent yet, and its cancel arrives. What do you do with both?
- Why should you not use the last free message for something small?
