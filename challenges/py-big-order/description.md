# The story

A large fund wants to sell 200,000 shares today. That is a large part of everything that is traded in this share. If you sell all of them at once, nobody wants to pay the normal price any more. So you divide the order into many small pieces. This is one of the most common tasks in algorithmic trading.

# What to build

Write the class `Strategy`. A new object is created for each day.

- `Strategy(shares, minutes)` gets the number of shares to sell and the number of minutes in the day: 200,000 and 390.
- `sell(minute, price, last_volume, left)` is called once per minute and returns how many shares to sell now, a whole number of at least 0.

The parameters of `sell` are:

- `minute`: from 0 to 389.
- `price`: the current price. It already contains what you have done to it before.
- `last_volume`: how many shares all others traded in the minute before. For minute 0, it is 0.
- `left`: how many shares you still have to sell. If you return more than that, only the rest is sold.

# What happens to the price

- For each share, you get a bit less than `price`. The more you sell compared to the volume of this minute, the more you lose: 0.01 + 0.15 * the square root of (your shares / volume of this minute).
- You do not know the volume of the current minute, only the one before. Usually, a lot is traded in the morning and in the evening, and little at noon.
- Every sale also pushes the price down a little for the rest of the day.
- Without you, the price moves randomly. A part of this movement are short waves that come back after a while.
- What is left after the last minute is sold at a terrible price: 2 below the market.

# The result

The result of a day compares your average price with the average market price of this day without you, in units of 1/100 percent. It is almost always negative, because selling costs something. -10 is better than -20.

# Points

- 0 points: the same number of shares every minute.
- 100 points: a strategy that looks at the time of the day and at the waves. You can get more.

# What I will ask

- What would change if the day of the customer was a very special one, with bad news in the morning?
- Why do we compare with the average price of the day and not with the first price?
