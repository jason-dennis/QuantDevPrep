# The story

An exchange always shows two prices for every symbol. The bid is the best price at which you can sell right now. The ask is the best price at which you can buy. Such a pair is called a quote. Quotes change all the time, and every change is a row in a table.

We have a second table with our own trades. To judge a trade, we have to know which quote was valid at that moment. The two tables have different times, so a normal join does not find anything.

# The tables

Both are pandas DataFrames.

`trades` has the columns:

- `time`: when the trade happened, a pandas timestamp.
- `symbol`: what was traded, a text.
- `price`: the price of the trade.
- `size`: the number of pieces.

`quotes` has the columns `time`, `symbol`, `bid` and `ask`. Each row says that these prices are valid from `time` on, until the next quote of the same symbol.

# What to build

- `add_quotes(trades, quotes)` returns a new table. It has all the rows and columns of `trades`, and two more columns at the end: `bid` and `ask`.

# Which quote belongs to a trade?

- It has the same symbol.
- Its time is not later than the time of the trade. A quote at exactly the same time counts.
- Of all these quotes, it is the latest one. If several of them have the same time, it is the one that comes last in the table `quotes`.
- If there is no such quote, `bid` and `ask` are NaN.

# The rules

- The rows of the result are in the same order as in `trades` and have the same index.
- Neither of the two tables is sorted.
- `trades` and `quotes` themselves do not change.
- 200,000 trades and 1,000,000 quotes take less than a few seconds.

# Example

```
quotes                         trades
09:00:00  ABC  10.0  10.2      09:00:05  ABC  10.2  100
09:00:10  ABC  10.1  10.3      09:00:10  ABC  10.1  200
                               08:59:59  ABC  10.0  50
```

The first trade gets 10.0 and 10.2. The second one gets 10.1 and 10.3, because the quote has exactly the same time. The third one gets NaN twice, because there was no quote yet.

# What I will ask

- What happens to your result if you take the nearest quote and not the last one before the trade?
- The clocks of the two systems differ by a few milliseconds. How would you notice that?
