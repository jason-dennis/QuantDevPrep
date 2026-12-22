# The story

A headline comes in: "Big Global Company Store opens". Which companies is it about? We know the names of 100,000 companies. A name can have one or more words, for example "Global" or "Big Global Company". Every company has a ticker, a short text such as `BGC`.

In this headline, there are three names: "Big Global Company", "Global", which is a part of it, and "Company Store", which shares the word "Company" with it. We want to find all of them.

# What to build

- `add(name, ticker)` adds a company. `name` is its name, and `ticker` is the text that `tags` returns for it. If this name was added before, it gets the new ticker.
- `tags(headline)` returns the tickers of all names that appear in the headline. If there are none, the list is empty.

# When does a name appear in a headline?

- All words of the name are in the headline, directly one after the other and in the same order.
- Only complete words count. The name "Ford" is not in "Oxford".
- Upper and lower case have to match in this stage.
- In this stage, words are separated by exactly one space, in names and in headlines.

# The order of the result

- The tickers are ordered by the position of the first word of the name in the headline.
- If two names start at the same word, the one with fewer words comes first.
- If a name appears twice in the headline, its ticker is in the result twice.

# The rules

- Names and tickers are never empty. The headline can be empty.
- `tags` must not go through all companies. With 100,000 companies, the tests search 100,000 headlines.

# Example

```
add("Global", "GLB");
add("Big Global Company", "BGC");
add("Company Store", "CPS");

tags("Big Global Company Store opens")
    -> {"BGC", "GLB", "CPS"}
tags("Big Global")        -> {"GLB"}
tags("Globalization")     -> {}
```

# What I will ask

- What is the cost for one headline? Does it depend on the number of companies?
- Would you compare letter by letter or word by word? What are the advantages?
