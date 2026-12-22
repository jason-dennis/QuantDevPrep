# The story

A trader has to buy an exact number of lots. A lot is a fixed number of shares. There are several places to buy them, called venues. At every try, the trader chooses one venue and gets some lots there. How many is luck, but we know the probabilities from the past.

The number has to be exact. Too few lots are useless, and too many are useless too, because nobody can give them back. And there are only a few tries before the market closes.

A colleague wrote the function `best_chance`. The result is right, but for realistic numbers it does not finish.

# How it works

- `venues` is a list with one entry for every venue. `venues[i][j]` is the probability to get exactly `j` lots in one try at venue `i`. All probabilities of one venue together are 1.
- After every try, the trader sees how many lots they got and then chooses the venue for the next try. They can use the same venue again, as often as they like.
- As soon as they have exactly the right number of lots, they stop. They have won.
- If they have too many lots, they have lost. If all tries are used and lots are still missing, they have lost too.

# What to do

- `best_chance(lots, tries, venues)` returns the probability to win if the trader always chooses the best venue. `lots` is how many lots are needed, and `tries` is how many tries there are.
- Rewrite it so that 1,000 lots with 1,000 tries take less than a second. You can change how `venues` is passed, for example as a `const` reference.
- The results have to be the same as before. A difference of 1e-9 is fine.

# The rules

- `lots` and `tries` are never negative. If `lots` is 0, the result is 1, also without any try. If `lots` is positive and `tries` is 0, the result is 0.
- `venues` can be empty. Then nobody can buy anything.
- Each venue has at least one number, and the venues can have different lengths. A venue can also have a probability for 0 lots, so a try can fail completely.
- One test needs only 1 lot but has 100,000 tries.

The small tests already pass with the old code. The big ones do not.

# Example

```
venue 0   {0.5, 0.5}        0 lots or 1 lot
venue 1   {0.2, 0.3, 0.5}   0, 1 or 2 lots

best_chance(2, 1, venues)  -> 0.5
best_chance(2, 2, venues)  -> 0.75
```

In the second call, the trader starts with venue 1:

- With 50 %, they get 2 lots and are done.
- With 30 %, they get 1 lot and need one more. Venue 0 gives exactly one with 50 %, and venue 1 only with 30 %. So the best chance is 50 %.
- With 20 %, they get nothing and need 2 lots with the last try. Only venue 1 can do that, with 50 %.

Together, this is 0.5 + 0.3 * 0.5 + 0.2 * 0.5 = 0.75. If they start with venue 0, it is only 0.5.

# What I look at

The tests only check the results and the time. In an interview, I also read the code: does it explain itself to somebody who does not know the problem?

# What I will ask

- How often does the old code calculate the same thing for 10 lots and 10 tries?
- How much memory do you need? Can it be less?
