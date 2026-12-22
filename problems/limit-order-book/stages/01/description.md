The exchange sends us orders, and we keep the ones that are waiting. In this first part, buy and sell orders never meet.

# What I need

- `submit(order)` puts the order into the book. It returns the trades it caused, so for now an empty list. It throws `std::invalid_argument` if the quantity is not positive or if an order with this id is waiting in the book.
- `cancel(id)` removes the order. It returns `false` if there is no such order.
- `best(side)` is the highest buy price or the lowest sell price, or `nullopt` if this side is empty.
- `volume_at(side, price)` is the total quantity waiting at this price.

# Think about

- About 95% of all orders are cancelled, so `cancel` must not search a whole price level.
- `best` and `volume_at` are called all the time.
- Never use a floating point type for a price. Be ready to tell me why.
