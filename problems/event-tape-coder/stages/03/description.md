# The story

Two people on the team have made two different tables, and both say that theirs is better. A better table makes the archive smaller. We need numbers to decide.

An event with a share of p costs `-log2(p)` bits. A share of 1/2 costs one bit, a share of 1/4 costs two bits, and a share of 1/8 costs three bits. The cost of a message is the sum of the costs of all its events.

# What to build

Add four methods to `EventCoder`:

- `double bits(std::string_view events) const` returns the cost of this message with our table, in bits. Do not round it. An empty message costs 0. It throws `std::invalid_argument` for an unknown event. Messages can have 50,000 events and more here.
- `double average_bits(const std::vector<EventWeight>& actual) const` returns the average cost of one event with our table, if the events really arrive with the shares in `actual`. The weights in `actual` can be larger than 65,535, and their order is not important. Rows with weight 0 have no effect. It throws `std::invalid_argument` if `actual` contains a code that is not in our table, or if all its weights together are 0. This includes an empty list.
- `static EventCoder fitted(std::string_view sample)` makes a new coder from a sample message. The table has one row for each different event in the sample, and the weight is how often it appears. The rows are ordered by code, compared as `char`. It throws `std::invalid_argument` for an empty sample. In this stage, a sample has at most 65,535 events.
- `const std::vector<EventWeight>& table() const` returns the table of the coder, in its order.

# Example

```
EventCoder c({{'N', 4}, {'C', 2}, {'M', 1}, {'T', 1}});
c.bits("N")     -> 1
c.bits("NCMT")  -> 9      // 1 + 2 + 3 + 3

EventCoder::fitted("NNCNTNCN").table()
                -> C 2, N 5, T 1
```

The events really arrive with N 5, C 3, T 2. This is what one event costs on average with three different tables:

```
table N 5, C 3, T 2  -> 1.485 bits
table N 1, C 1, T 1  -> 1.585 bits
table N 1, C 1, T 8  -> 2.722 bits
```

# What I will ask

- For which events does this method save the most, and for which does it save nothing?
- What does it cost to use yesterday's table today?
- What happens to an event that was not in the sample at all? What would you do about it?
