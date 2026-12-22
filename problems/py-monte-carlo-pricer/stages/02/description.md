# The story

For the first option, only the final price was important. Other contracts look at the whole way. An Asian option pays for the average price, because a single final price is easy to manipulate. A barrier option is cheaper, but it ends without any payment if the price ever gets too high. For both, there is no simple formula any more.

# What to build

Three functions. All of them get `normals` as a two-dimensional array. It has one row for each simulation and one column for each step in time.

- `simulate_paths(spot, rate, volatility, years, normals)` returns the prices of all simulations as an array. It has one row for each simulation. The first column is `spot`, and then there is one column for the price after each step. So it has one more column than `normals`.
- `price_asian_call(spot, strike, rate, volatility, years, normals)` returns an `Estimate` for an Asian call option.
- `price_barrier_call(spot, strike, barrier, rate, volatility, years, normals)` returns an `Estimate` for a call option with a barrier. `barrier` is the price at which it ends.

The other parameters have the same meaning as in stage 1.

# How a path is calculated

- All steps have the same length: `years` divided by the number of steps. Call it dt.
- The price after a step is the price before it times exp((rate - volatility² / 2) * dt + volatility * sqrt(dt) * z). Here, z is the random number for this simulation and this step.

# What do the options pay?

- The Asian option pays the average price minus the strike, or 0 if this is negative. The average contains the prices after all steps, but not the price today.
- The barrier option pays the final price minus the strike, or 0 if this is negative. But it pays 0 if any price of the path is equal to the barrier or higher. The price today counts here too.

Both payments happen at the end, so they are multiplied by exp(-rate * years). `price` and `error` are calculated from these values as in stage 1.

# The rules

- 100,000 simulations with 250 steps take a few seconds at most. Do not use a loop over the simulations.
- `price_call` stays as it is.

# Example

With spot 100, rate 0, volatility 0.2 and 1 year, and one simulation with the random numbers 1 and -1:

```
simulate_paths(...)  -> 100, 114.045, 98.0199
```

For a strike of 100, the average of 114.045 and 98.0199 is 106.032, so the Asian option pays 6.032. The barrier option pays 0, because the final price is below the strike.

# What I will ask

- We only look at the price after each step. Is the price of the barrier option too high or too low because of that?
- How much memory do 1,000,000 simulations with 250 steps need? What can you do about it?
