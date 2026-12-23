# The story

Other parts of the program want to know when a price changes. So they give us a function, and we call it. This sounds easy. But such a function can do anything: remove itself, add another one, or set a price on the same board. A simple loop over all functions does not survive that.

# What to build

- `int subscribe(listener)` adds a function. `listener` is a `std::function<void(const std::string& symbol, int price)>`. It returns the number of this listener. The first one gets 0, the next one 1, and so on. Numbers are never used again.
- `bool unsubscribe(int id)` removes a listener. It returns `false` if there is none with this number.
- `set` first stores the price as before. Then it calls all listeners with the symbol and the price, in the order of their numbers. It does so for every call, also if the price is the same as before.

# What a listener may do while it is called

- It may call every method of the board.
- It may remove itself. Its own data has to stay alive until it returns.
- It may remove another listener. If that one has not been called yet for this price, it is not called any more.
- It may add a new listener. The new one is not called for the current price, only for later ones.
- It may call `set`. This is a new round with all listeners. After that, the current round continues. The listeners in it still get the symbol and the price of the current round.
- It may remove the symbol of the current price.

# The rules

- If a listener throws, the exception goes on to the caller of `set`. The price is already stored, and the other listeners of this round are not called. The board can still be used.
- `symbol` is valid during the whole call of a listener, no matter what it does.

# Example

```
std::string log;
int first = b.subscribe([&](const std::string& s, int p) {
    log += s + std::to_string(p) + " ";
    b.unsubscribe(first);
});
b.set("A", 1);
b.set("A", 2);
log               -> "A1 "
```

# What I will ask

- Somebody calls `b.set(b.newest(1)[0], 5)`. How long does this text live? And what if the text belonged to the board itself?
- Two listeners change the price again and again as an answer to each other. What happens, and whose problem is it?
