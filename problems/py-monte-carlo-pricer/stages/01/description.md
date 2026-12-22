# The story

A call option is a contract. It gives us the right to buy a share at a fixed price, the strike, at a fixed time in the future. If the share is worth more than the strike then, we win the difference. If it is worth less, we do nothing and win 0. What is a fair price for this contract today?

One way to find out is to simulate the future many times, to calculate what we win each time, and to take the average.

# What to build

The class `Estimate` is already in the file.

- `price_call(spot, strike, rate, volatility, years, normals)` returns an `Estimate`.

The parameters:

- `spot`: the price of the share today.
- `strike`: the price at which we can buy it.
- `rate`: the interest rate per year, for example 0.05 for 5 %.
- `volatility`: how much the price moves per year, for example 0.2 for 20 %.
- `years`: the time until the end of the contract, in years.
- `normals`: a NumPy array with random numbers from the standard normal distribution. There is one simulation for each number.

# How it is calculated

For every random number z:

- The price of the share at the end is spot * exp((rate - volatility² / 2) * years + volatility * sqrt(years) * z).
- The payment is the price at the end minus the strike, or 0 if this is negative.
- The value today is the payment times exp(-rate * years), because we get the money only at the end.

The fields of the `Estimate`:

- `price`: the average of these values.
- `error`: the standard error of this average. It is the sample standard deviation of the values, which divides by n - 1, divided by the square root of n. Here, n is the number of simulations.

# The rules

- `normals` has at least 2 numbers and does not change.
- Do not create random numbers yourself.
- One million simulations take less than a second.

# Example

With spot 100, strike 100, rate 0, volatility 0.2 and 1 year:

```
price_call(..., np.array([-1.0, 0.0, 1.0]))
    -> price 6.573912, error 6.573912
```

The final prices are 80.25, 98.02 and 119.72. Only the last one brings a payment, 19.72, and a third of that is 6.57.

# What I will ask

- You want an error that is 10 times smaller. How many simulations do you need?
- There is an exact formula for this option. Why would anybody use a simulation?
