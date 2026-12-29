# The story

The same share can be bought at five exchanges. We call them venues. A program that decides where to send an order is called a smart order router, and every trading company has one. The difficult part: nobody tells you how many shares are available. You send an order for 300 shares and get back 120. Then you know that there were 120. If you get all 300, there could have been 301 or 5,000.

# What is already there

`market.h` has the fees and other numbers. `Shares` is an array with one number for each of the five venues.

# What to build

Write the class `Strategy`. A new object is created for each day. A day has 10,000 orders.

- `route(quantity)` divides an order. `quantity` is the number of shares to buy, from 100 to 2,000. It returns how many shares are sent to each venue. No number is negative, and together they are not more than `quantity`.
- `on_result(sent, bought)` is called after each order. `sent` is what you have returned, and `bought` is how many shares you really got at each venue.

# What an order costs

All costs are in units of 1/100 cent.

- Each share that you get costs the fee of its venue, from `kFees`. The last venue even pays you 8 for each share.
- Each venue that gets a part of the order costs `kMessage` = 1,000, no matter how large the part is.
- Each share that you do not get, or that you have not sent anywhere, costs `kMissedShare` = 100. You have to buy it a moment later at a worse price.

# How many shares are available?

- For each order, each venue has a new random number of shares. Often it is small, and sometimes it is very large.
- Each venue has a usual size. The cheap venues are usually smaller.
- From time to time, the size of a venue changes, and sometimes it is almost empty for a while. Nobody tells you.

# The result

The costs of all orders divided by the number of all shares, as a negative number. -40 is better than -50.

# Points

- 0 points: the same part for every venue.
- 100 points: a strategy that learns the sizes. You can get more.

The whole run has to be finished within the time limit, so `route` must be fast.

# What I will ask

- You got everything that you wanted. What have you learned about this venue, and what not?
- How do you notice that a venue is good again if you never send anything there?
