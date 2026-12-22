# The story

Our simulation is too inexact, and four times as many simulations only cut the error in half. But there are tricks that make better use of the same random numbers. You will use two of them.

# What to build

Two functions with the same parameters as before:

- `price_call_antithetic(spot, strike, rate, volatility, years, normals)` prices the simple option from stage 1. `normals` has one dimension.
- `price_asian_call_control(spot, strike, rate, volatility, years, normals)` prices the Asian option from stage 2. `normals` has two dimensions.

Both return an `Estimate`.

# The first trick: use both signs

If z is a random number, then -z is just as likely. So calculate the value today for z and for -z, and take the average of these two values. This gives one number for each entry of `normals`.

- `price` is the average of these numbers.
- `error` is their sample standard deviation divided by the square root of how many there are. This is the length of `normals`, and not twice as much, because the two values of a pair are not independent.

# The second trick: use something that we know

In every simulation, we also know the final price of the share. Its value today is the final price times exp(-rate * years), and the true average of this value is known exactly: it is `spot`. If our simulations gave too much on average for the share, they probably also gave too much for the option. So we can correct it:

- For each simulation, let v be the value today of the Asian option as in stage 2, and let c be the final price times exp(-rate * years).
- Let b be the slope of the best line of v against c. It is the sum of (c - mean of c) * (v - mean of v), divided by the sum of (c - mean of c) squared.
- The corrected value of a simulation is v - b * (c - spot).
- `price` is the average of the corrected values, and `error` is their sample standard deviation divided by the square root of the number of simulations.

# The rules

- The functions from the stages 1 and 2 stay as they are.
- 1,000,000 random numbers for the first function take less than a second.

# Example

With spot 100, strike 100, rate 0, volatility 0.2 and 1 year:

```
price_call_antithetic(..., np.array([0.0, 1.0]))
    -> price 4.930434, error 4.930434
```

- For 0, both values are 0.
- For 1, the values are 19.7217 and 0, so the average of the pair is 9.8609.

# What I will ask

- For which options does the first trick help a lot, and for which not at all?
- What makes a good second value for the correction?
