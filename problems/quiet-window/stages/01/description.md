# The story

Every night, our server runs a list of jobs: a backup, a report, some emails. Only one job can run at a time. We want to install an update, and during the update no job may run. So the question is: what is the longest time without any job?

All times are whole minutes since the beginning of the night. The night begins at 0 and ends at `length`.

# What to build

- `NightPlan(length)` creates a plan without jobs. `length` is the length of the night in minutes.
- `add(name, start, end)` adds a job. `name` is its name, `start` is the minute when it begins, and `end` is the minute when it is finished. It returns `true` if the job was added. If one of the rules below is broken, it returns `false`, and nothing changes.
- `remove(name)` removes the job with this name and returns `true`. It returns `false` if there is no such job. After that, the name and the time can be used again.
- `longest_quiet()` returns the length of the longest time without any job, in minutes. The time from 0 to the first job counts, and the time from the last job to the end of the night counts too. Without any job, it is the whole night. If there is no free minute, it is 0.

# When can a job be added?

- `start` is not negative, and `end` is not after the end of the night.
- `start` is smaller than `end`.
- No other job in the plan has the same name.
- It does not overlap with another job. A job runs from `start` up to `end`, but `end` itself does not belong to it any more. So one job can start in the same minute in which another one ends.

# The rules

- There can be 100,000 jobs. `add` and `remove` must not look at all of them.
- `longest_quiet` may look at all jobs.

# Example

```
NightPlan p(100);
p.longest_quiet()          -> 100
p.add("backup", 10, 30)    -> true
p.add("report", 30, 40)    -> true
// overlaps with "report"
p.add("index", 35, 50)     -> false
p.add("mail", 80, 90)      -> true
p.longest_quiet()          -> 40     // from 40 to 80
p.remove("report")         -> true
p.longest_quiet()          -> 50     // from 30 to 80
```

# What I will ask

When you add a job, which other jobs do you have to check, and why is that enough?
