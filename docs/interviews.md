# Interviews

An interview is a problem that nobody can see before it begins, with a time limit. Afterwards, it becomes a normal problem.

# Files

- `interviews/<id>/`: a problem in the same format as in `problems/`, see `problem-format.md` and `python-problems.md`
- `interviews/plan.json`: the time for each one

```
{"formatVersion": 1, "interviews": [{"problem": "iv-example", "minutes": 60}]}
```

Every folder is in the plan exactly once. No id is also used in `problems/`.

# The rules

- Before the start, the app shows only a number, the language, the minutes and the number of stages. The title, the statement and the category are secret.
- The time runs on the server. It goes on if the page is closed or the app is restarted.
- During the interview, there are no hints and no model solution. Run and Submit work as usual.
- A submission that was sent before the end counts, also if its tests finish later.
- It ends when all stages are passed, when the time is over, or when the user gives up.
- After that, it is a normal problem with hints and the model solution. The code is kept, so the user can finish it without a time limit.
- Each interview can be done only once.

If you want to be surprised, do not look into this folder.
