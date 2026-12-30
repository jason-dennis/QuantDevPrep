# The story

In a research team, nobody has one signal that is always right. They have many weak ones, and each of them is right only a little more often than wrong. The art is to combine them. If you trust a signal too early, you have only learned the noise. If you wait too long, you miss what is there.

# What to build

Write the class `Strategy`. A new object is created for each period of three years with 750 days.

- `Strategy(signals)` gets the number of signals, 30.
- `predict(signals)` is called every morning. `signals` is a table with 60 rows, one for each share, and 30 columns, one for each signal. It returns an array with 60 numbers: the larger, the more you expect that this share will rise today, compared with the others.
- `learn(signals, returns)` is called every evening with the same table and an array with 60 numbers: how much each share has really risen, compared with the average of all.

Each signal has the average 0 and the standard deviation 1 on every day.

# What is hidden in the signals

- A few hidden causes move the prices a little. Many signals show one of them, more or less clearly. So several signals can say the same.
- About half of the signals are only noise. Some of them have noise in common.
- For some causes, a high signal means that the price falls.
- Some causes stop working one day. Nobody tells you.
- The largest part of every movement is random. Sometimes it is very large.

# The result

The average correlation between your forecast and what really happened, over all days after the first 60, in percent. Only the order and the distances of your numbers count, not their size.

5 percent sounds like nothing. With enough shares and days, it is a lot.

# Points

- 0 points: the average of all signals, each with the sign that was right more often.
- 100 points: a strategy that learns how useful each signal is, and is careful. You can get more.

# What I will ask

- Two signals are almost the same. What happens to a normal linear regression?
- You have tested 30 signals, and one of them looks great. How do you know that it is not luck?
