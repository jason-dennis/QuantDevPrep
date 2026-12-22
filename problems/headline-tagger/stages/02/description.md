# The story

Journalists do not follow our rules. Today, we missed the headline "ACME's profit rises", because we only know "Acme". We also missed "Acme, Global: no deal", because of the comma and the colon.

# What to build

`add` and `tags` keep their parameters. What changes is how a text is divided into words. The new rules count for names in the same way as for headlines.

# What is a word?

- A word is a sequence of letters and digits that is as long as possible. Letters are `a` to `z` and `A` to `Z`, digits are `0` to `9`.
- Every other character separates words: spaces, commas, `&`, and all bytes above 127 too. There can be several of them in a row. So `AT&T` has the two words `AT` and `T`.
- Upper and lower case do not matter any more. `ACME`, `Acme` and `acme` are the same word.
- If an apostrophe and an `s` or `S` come directly after a word, and no letter or digit follows after that, these two characters are ignored. So `Acme's` is the word `acme`. But `O'Shea` has the two words `o` and `shea`, because more letters follow.
- The rule with the `s` only counts directly after a word. In the text `the 's`, there is a space in front of the apostrophe, so the `s` is a word of its own.

# What else changes

- Every ticker is in the result at most once, at the position where it would appear first. This also counts if two different names have the same ticker.
- A name without any word, for example "?!", is ignored by `add`.

The order of the result is the same as in stage 1.

# Example

```
add("AT&T", "T");
add("Acme", "ACME");
add("Acme Rockets", "ACME");

tags("ACME's deal with at&t: Acme wins")
    -> {"ACME", "T"}
tags("Acme Rockets fly")   -> {"ACME"}
tags("(at t)")             -> {"T"}
```

# What I will ask

- With these rules, which wrong results do you expect? Think of a company with the name "Target".
- What would you do with letters like `é`?
