# The story

The venues want a fee for every try, also if we get nothing. So sometimes it is better to give up, or not to start at all.

# What to build

Add one method to `FillPlanner`:

- `double best_profit(int lots, int tries, double reward, const std::vector<double>& costs) const` returns the average profit if the trader always decides in the best way.

The parameters:

- `lots` and `tries` have the same meaning and the same limits as in `chance`. If they are outside of the limits, it throws `std::out_of_range`.
- `reward` is the money that we earn if we have exactly the right number of lots at the end.
- `costs[i]` is the fee for one try at venue `i`. The list has one number for each venue.

# The rules

- For exactly the right number of lots, we earn `reward`, once. For too many or too few lots, we earn nothing.
- Every try costs its fee, no matter what happens.
- Before every try, the trader can also decide to stop. Then there are no more fees and no reward.
- So the result is never negative: in the worst case, the trader does not even start.
- If `lots` is 0, the result is `reward`.
- `reward` and the fees are not negative. A difference of 1e-9 is fine.

# Example

With the two venues from stage 1:

```
best_profit(2, 1, 100, {10, 20})  -> 30
best_profit(2, 1, 100, {10, 60})  -> 0
best_profit(0, 3, 100, {10, 20})  -> 100
```

In the first call, there is one try, and only venue 1 can give 2 lots. It succeeds with 50 %, so we earn 50 on average and pay 20. In the second call, the same try costs 60. We would lose 10 on average, so it is better not to start.

# What I look at

Does the calculation for one try at one venue exist only once in your code?

# What I will ask

Can the best first venue be a different one now, compared to stage 2? Find a simple example.
