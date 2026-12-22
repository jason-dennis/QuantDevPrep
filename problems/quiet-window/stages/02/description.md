# The story

The longest free time is too short for the update. We are allowed to change the start of a few jobs. But each job needs the results of the one before it, so their order has to stay the same.

# What to build

`longest_quiet` gets a parameter:

- `Minutes longest_quiet(std::size_t shifts = 0) const` returns the longest time without any job that is possible if you give at most `shifts` jobs a new start. Without an argument, it returns the same as in stage 1.

This only answers a question. The jobs in the plan do not really move.

# What is allowed when a job gets a new start?

- It can start earlier or later, by any number of minutes.
- It keeps its length.
- It stays inside the night and does not overlap with another job.
- The order of all jobs stays the same.
- At most `shifts` jobs get a new start. All other jobs stay exactly where they are.

# The rules

- `shifts` can be any number, also larger than the number of jobs. Be careful with the largest possible `std::size_t`.
- With 100,000 jobs, the time must not depend on `shifts`.

# Example

The night has 100 minutes. `backup` runs from 10 to 30, `report` from 30 to 40, and `mail` from 80 to 90. The free times are 0 to 10, 40 to 80, and 90 to 100.

```
longest_quiet()   -> 40
longest_quiet(1)  -> 50
longest_quiet(2)  -> 50
longest_quiet(3)  -> 60
```

- With one job: `mail` starts at 90 instead of 80. Then the time from 40 to 90 is free.
- With three jobs: `backup` starts at 0, `report` at 20 and `mail` at 30. Then everything from 40 to 100 is free.

# What I will ask

- What happens to the free times next to a job when you give it a new start?
- Why are the lengths of the jobs not important for the answer?
