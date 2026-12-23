# The story

You have a new job at a small online shop. On your first day, you get the code of the shopping basket. "It works most of the time," says your colleague. But customers find things in their basket that somebody else has bought, and some totals are wrong by one cent.

# What is already there

The class `Basket` in the file has several mistakes. The descriptions in the code say what each method should do, but not everything. Here are the complete rules.

# What each method should do

- `Basket(notes=None)` creates an empty basket. `notes` is a list of texts. The basket has its own copy in `self.notes`. Without a parameter, the list is empty. No basket ever shares anything with another one.
- `self.items` is a dict with the name of each item as the key and `[price, count]` as the value. The order is the one in which the items were added for the first time.
- `add(name, price, count=1)` puts some pieces of an item into the basket. `price` is the price of one piece in cents. If the item is already there, its count grows by `count`, and the new price replaces the old one.
- `remove_expensive(limit)` removes all items whose price for one piece is larger than `limit`. It returns a list with their names, in the order of the basket.
- `count()` returns the number of all pieces, not the number of different items.
- `total(percent_off=None)` returns the price of everything in cents. With `percent_off`, a whole number from 0 to 100, the customer pays only the rest, rounded down to a whole cent. An empty basket costs 0. The result is always a whole number.
- `merge(other)` puts everything from another basket into this one, as if each item had been added with `add`, in the order of the other basket. The notes of the other one are added at the end. The other basket does not change. A basket can also be merged with itself. Then everything is there twice.

# The rules

- The names of the methods and their parameters stay the same.
- Keep the structure of the class. Fix the mistakes, do not write something completely different.

# Example

```
a = Basket(); a.add("tea", 250); a.add("tea", 240, 2)
b = Basket()
b.items          -> {}
a.items          -> {"tea": [240, 3]}
a.count()        -> 3
a.total()        -> 720
a.total(10)      -> 648
```

With the old code, 30 percent off 170 cents was 118 and not 119.

# What I will ask

- How many mistakes did you find? Which one was the most dangerous, and why did nobody notice it at first?
- How would you find such mistakes automatically?
