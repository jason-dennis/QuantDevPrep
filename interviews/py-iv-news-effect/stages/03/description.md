# What is new

Two problems were found. Many companies publish their numbers at 18:00, when the market is already closed. And on some days, 40 companies of the same kind have news. Their shares move together, so these are not 40 independent pieces of information.

# After the close

- `event_returns` gets a new last parameter `close`, a text such as `"16:00"`, which is also the default.
- The dates of the events can now have a time. An event before `close` belongs to its day. An event at `close` or later belongs to the next day. If there is no trading then, it is the next trading day after that, as before.
- A date without a time is midnight, so it belongs to its day.

# Groups

- `average_effect(windows, groups)` gets a new parameter `groups`, a Series with the name of a group for each event. The labels of its index are the ones of `windows`, but it can have more of them, in another order.
- First take the average of each group for each day. Then calculate everything as before, with the groups instead of the events. So n is the number of groups, and each group counts the same.
- Without `groups`, everything is as in stage 2.

# Example

```
event_returns(prices, events, 0, 1, close="16:00")
an event on Monday 15:59   -> day 0 is Monday
an event on Monday 16:00   -> day 0 is Tuesday
an event on Friday 18:00   -> day 0 is Monday
```

# What I will ask

- What happens to `t` if you forget the groups? Does the effect look better or worse than it is?
- You trade at the closing price of day 0. Which returns can you really earn?
