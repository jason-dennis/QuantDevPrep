# The story

Every order event of the day is written to an archive. An event is one character, for example `N` for a new order, `C` for a cancelled order and `T` for a trade. A message is a sequence of events, such as `NCT`.

New orders are far more common than trades. We want to use that: a message with common events should need less space than one with rare events. The idea is to give every possible message its own part of the numbers between 0 and 1. Common messages get a large part, rare ones get a small part.

# How a message becomes an interval

You have a table with a weight for every event. The share of an event is its weight divided by the sum of all weights.

- Start with the interval from 0 to 1.
- Split the interval into one part for each row of the table, from left to right, in the order of the table. The size of a part is the size of the whole interval times the share of the event.
- Take the part of the first event in the message. This is the new interval.
- Split the new interval in the same way, and take the part of the second event. Go on until the message is over.

The last interval stands for the whole message.

# What to build

The types `EventWeight` and `Interval` are already in the file. An `EventWeight` is one row of the table, with the character `code` and its `weight`. An `Interval` contains all numbers x with `low` <= x < `high`.

Write the class `EventCoder`:

- `EventCoder(table)` stores the table. `table` is a list of `EventWeight`, and its order matters. It throws `std::invalid_argument` if the table is empty, if a weight is 0, if the same code appears twice, or if the sum of all weights is larger than 65,535.
- `encode(events)` returns the final interval of a message. `events` is the message, one character per event. For an empty message, the result is the interval from 0 to 1. It throws `std::invalid_argument` if the message contains an event that is not in the table.

# The rules

- A code can be any `char`, also 0 or a negative one.
- A table with only one event is allowed. Then every message has the interval from 0 to 1.
- Messages have at most about 15 events in this stage, so `double` is exact enough. The tests accept a difference of 1e-12.

# Example

The table is `{{'N', 5}, {'C', 3}, {'T', 2}}`. The shares are 50 %, 30 % and 20 %.

```
encode("N")    -> low 0,    high 0.5
encode("C")    -> low 0.5,  high 0.8
encode("T")    -> low 0.8,  high 1
encode("NCT")  -> low 0.37, high 0.4
```

The last one step by step:

```
start          0     to 1
after N        0     to 0.5   the first 50 %
after C        0.25  to 0.4   from 50 % to 80 % of that
after T        0.37  to 0.4   the last 20 % of that
```

# What I will ask

- What does the width of the final interval tell you about the message?
- Why does a common event need less space than a rare one?
- How would you get the message back? Explain it before you write any code.
