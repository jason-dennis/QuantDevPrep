# The story

The strategy for `GLB` started to trade because of news about "Big Global Company". The two companies have nothing to do with each other. For some strategies, only the longest name in a headline should count.

Also, companies disappear or get new names. Our program runs for years, so old names have to go away again.

# What to build

Add two methods. `add` and `tags` stay as they are.

- `std::vector<std::string> main_tags(std::string_view headline) const` returns only the tickers of the longest names, see below.
- `bool remove(std::string_view name)` removes a name. It returns `true` if this name was added before, and `false` if it is not known. The rules for words count here too, so `remove("ACME")` removes "Acme".

# How main_tags works

Go through the words of the headline from left to right:

- Look for all names that start at the current word. If there is at least one, take the one with the most words. Add its ticker to the result and continue with the word after this name. So its words cannot be part of another name.
- If no name starts at the current word, continue with the next word.
- As in `tags`, every ticker is in the result at most once.

# What remove must not break

- All other names are still found. This includes shorter names at the beginning of the removed one and longer names that begin with it.
- The beginning of a name is not a name. If only "North Bank" was added, `remove("North")` returns `false`.
- The memory of a removed name is freed.

# Example

With the three names from stage 1:

```
main_tags("Big Global Company Store")  -> {"BGC"}
main_tags("Global Company Store")      -> {"GLB", "CPS"}
main_tags("Big Global deal")           -> {"GLB"}
```

In the last headline, "Big Global" looks like the beginning of "Big Global Company", but the next word does not fit. So no name starts at "Big", and we continue with "Global".

```
remove("Global")               -> true
remove("Global")               -> false
tags("Big Global Company")     -> {"BGC"}
```

# What I will ask

One thread searches headlines while another one adds names. How do you do that without making the search slow?
