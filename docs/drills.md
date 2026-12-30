# Drills

Short exercises without code. All of them are JSON files in `drills/`, and all have `"formatVersion": 1`. Texts use the same Markdown as the problems.

# Quiz

`drills/quiz/<id>.json` is one section, with `id`, `title` and `questions`. Each question has an `id`, a `type`, a `question` and an `explanation`. The types are:

- `choice`: `options` is a list of 4 texts, and `answer` is the position of the right one, beginning with 0. The app must show the options in random order.
- `number`: `answer` is a number, and `tolerance` says how far away an answer may be.
- `text`: `answer` is what a program prints. Compare without spaces at all.
- `open`: `points` are 3 things that a good answer contains. The user writes an answer, sees the points, and ticks the ones that they had. At least 2 of 3 count as right.

# Repetition

Each question has a box from 0 to 5. A new question is in no box.

- A right answer moves it one box up, from a new question to box 1. A wrong answer moves it to box 0.
- After an answer, the question is due again after 0, 1, 3, 7, 14 or 30 days for the boxes 0 to 5. The day begins at 04:00 local time.
- A session has up to 15 questions: first the ones that are due, the oldest first, and then new ones.
- A wrong question comes again at the end of the same session. This second answer does not change the box.

# Choose the structure

`drills/structures.json` has `scenarios`. Each one has an `id`, a `title`, a `difficulty`, a `story`, `operations` with numbers, `answer`, 3 or 4 `points`, and a `trap`, which is a common wrong choice. `change` is a new requirement with its own `story`, `answer` and `points`.

- First, the user sees the story and the operations, and has 5 minutes to write which structures they take and why. The time is only shown. Nothing is stopped.
- Then they see the answer, the points and the trap, and tick the points that they had.
- Then the change comes, with the same steps and 3 minutes.
- The result is the number of ticks out of all points.

# Probability

`drills/probability.json` has `problems`. Each one has an `id`, a `topic`, a `difficulty`, a `title`, a `question`, a `hint`, an `answer`, a `tolerance` and an `explanation`.

- `answer` is a text: a whole number, a decimal number or a fraction such as `3/8`.
- The user may type any of these, also with a comma or a percent sign. `37.5%`, `0.375`, `0,375` and `6/16` are all the same as `3/8`.
- An answer is right if it is at most `tolerance` away. If the tolerance is 0, allow 0.000000001 for the calculation.

# Mental maths

The app creates these questions itself, with a time limit of 2, 5 or 8 minutes. Each right answer is 1 point, each wrong one -1, and skipping is 0. There are three levels:

- Level 1: sums and differences up to 200, products up to 12 * 12, and exact divisions of these.
- Level 2: sums and differences up to 1,000, products of two digits and one digit, exact divisions of these, and sums and differences with one or two decimals up to 20.
- Level 3: products of two numbers with two digits, sums of two fractions with denominators up to 12, percentages such as 15 % of 240 with a result that has at most two decimals, and products of a number with one decimal and one with one or two digits.

All kinds of a level are equally likely. The same question does not come twice in a row.
