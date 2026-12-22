Next, the strategy wants the highest and the lowest price in the window.

# What I need

- `high(now)` and `low(now)`, both `std::optional<std::int64_t>`. They are `nullopt` without trades in the window.

This is harder than the average. When the highest trade leaves the window, you need to know the next one, and a sum does not tell you that. Averaged over many calls, every operation should still take constant time.
