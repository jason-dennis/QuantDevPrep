# The story

Now we can answer the real question. The fair price of a symbol is in the middle between bid and ask. If we buy, we usually pay a bit more than that. If we sell, we get a bit less. This difference is what a trade costs. We want to know in which symbols our trades are expensive.

# What to build

- `execution_costs(trades, quotes, max_age=None)` returns a table with one row for each symbol. The parameters have the same meaning as in `add_quotes`, and the quotes are found by the same rules.

The index of the result is the symbol, in alphabetical order. These are the columns, in this order:

- `trades`: the number of trades of this symbol.
- `buys`: how many of them were buys.
- `sells`: how many of them were sells.
- `cost_bps`: the average cost in basis points. One basis point is 0.01 %.

# How it is calculated

- The middle is (bid + ask) / 2.
- A trade above the middle is a buy, and a trade below the middle is a sell. A trade exactly in the middle is neither of them, but it still counts in `trades`.
- The cost of a trade in basis points is the distance between its price and the middle, divided by the middle, times 10,000. The distance is never negative.
- `cost_bps` is the average of these costs, weighted by `size`. A trade with 200 pieces counts twice as much as one with 100 pieces.

# The rules

- Trades without a quote are left out completely. A symbol for which no trade is left has no row.
- All sizes are larger than 0.
- The result can be empty, but it always has these four columns.
- 200,000 trades and 1,000,000 quotes still take less than a few seconds. Do not use a loop over the rows.

# Example

The quote of ABC is 99 and 101, so the middle is 100. There are two trades: 100 pieces for 101, and 300 pieces for 99.5.

```
     trades  buys  sells  cost_bps
ABC       2     1      1      62.5
```

The first trade costs 100 basis points and the second one 50. The average is (100 * 100 + 50 * 300) / 400 = 62.5.

# What I will ask

- We decide with the price whether a trade was a buy or a sell. When is that wrong?
- A symbol has a very low cost here, but we still lose money when we trade it. What did we forget?
