# The story

Good news: it turns out that single jobs do not depend on the others so much. We may take one job and put it anywhere in the night, also between two other jobs.

# What to build

- `Minutes longest_quiet_with_one_move() const` returns the longest time without any job that is possible if at most one job gets a new start. You can choose which one.

The plan itself does not change. `longest_quiet(shifts)` stays as it is.

# What is allowed?

- One job can start at any minute where it fits. It can go past other jobs, so the order can change.
- It keeps its length, stays inside the night, and does not overlap with another job.
- All other jobs stay exactly where they are.
- You can also leave everything as it is, if that is the best.

# The rules

- With 100,000 jobs, it still has to be fast. Do not compare every job with every free time.

# Example

The night has 100 minutes. `a` runs from 5 to 30, `b` from 60 to 70, and `c` from 85 to 90.

```
longest_quiet()                -> 30
longest_quiet(1)               -> 45
longest_quiet_with_one_move()  -> 55
```

`b` has a length of 10, and it fits exactly between 90 and 100, behind `c`. Then the time from 30 to 85 is free, which is 55 minutes. In stage 2, `b` had to stay between `a` and `c`, so only 45 minutes were possible.

# What I will ask

What changes if two jobs may be moved anywhere?
