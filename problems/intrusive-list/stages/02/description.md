# The story

Now we want to go through the list with a normal `for` loop, and use `std::find_if` or `std::distance` with it. For that, the list needs iterators. An iterator is a small object that knows one position.

# What to build

- `begin()` and `end()` return iterators. For a `const` list, the elements are `const` too.
- `iterator_to(element)` returns the iterator of an element that is in a list. It is `static`.
- `insert(position, element)` puts an element before this position and returns its iterator. `position` can also be `end()`. As in stage 1, the element leaves its old place first. If `position` is the element itself, nothing changes.
- `erase(position)` removes the element at this position and returns the iterator behind it.

The types are called `iterator` and `const_iterator`.

# What the iterators can do

- They work in both directions: `++` and `--`, both before and after the variable. `--list.end()` is the last element.
- `*it` is a reference to the element, and `it->member` works.
- Two iterators are equal if they are at the same position.
- An `iterator` can be converted to a `const_iterator`, but not the other way round.
- Both can be created without a position, and both fulfill `std::bidirectional_iterator`.

# The rules

- An iterator stays valid as long as its element is in the list, no matter what happens to other elements.
- So it is possible to remove elements while you go through the list, with the result of `erase`.

# Example

```
for (Order& o : list) o.id *= 10;
auto it = std::ranges::find(list, 20, &Order::id);
it = list.erase(it);
list.insert(it, a);
std::distance(list.begin(), list.end())
```

# What I will ask

- What has to be changed if we want to go through the list while another thread removes elements?
- Why can the same trick not give you a random access iterator?
