# The story

Now we know what the number means: `report` looks at every price and counts the minutes until the next higher price comes. The result is the longest of these times. If no price ever has a higher one after it, the result is -1.

The clients like this and want to see it for every single price, not only the longest time.

# What to build

- `std::vector<int> waits(const std::vector<int>& prices)` returns a list with one number for every price, in the same order. `prices` is the same list as for `report`.
- `report(prices)` still works as before.

# The rules

- The number for the price at position `i` is `j - i`, where `j` is the position of the first price after `i` that is higher than `prices[i]`. An equal price is not higher.
- If there is no higher price after it, the number is -1.
- For an empty list, the result is empty.
- 500,000 prices take less than a second.
- `report` should not do the same work again in a different way. It can use `waits`.

# Example

```
waits({5, 1, 2, 9, 4})  -> {3, 1, 1, -1, -1}
waits({})               -> {}
```

The first price is 5. The prices 1 and 2 are not higher, but 9 is. It comes 3 positions later. After 9 and after 4, there is no higher price.

# What I will ask

How much code did you have to write for this? What does that tell you about your version from stage 1?
