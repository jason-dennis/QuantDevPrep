# The story

Every order is in two lists: the list of all orders at its price, and the list of all orders of its customer. And sometimes an order is destroyed while it is still in a list. Until now, the list then has a link to memory that does not exist any more.

# What changes

- `Link` becomes a class template `Link<Tag>`, and the list becomes `IntrusiveList<T, Tag>`. A tag is any type, for example an empty struct. It is only a name: a list with a certain tag uses the `Link` with the same tag.
- An element can inherit from several `Link` classes with different tags. So it can be in several lists at the same time.
- Both have the default `DefaultTag`, an empty struct in your file. So `Link<>` and `IntrusiveList<T>` work as before.

# New rules

- When an element is destroyed, it leaves all its lists by itself.
- An element can now be copied. The copy is not in any list. If something is assigned to an element, it stays exactly in the lists in which it was before.
- For an element with several links, `element.Link<Tag>::is_linked()` asks for one of them. This works automatically.
- `remove` only takes the element out of the list with the tag of this class.
- A list can be destroyed before or after its elements.

# Example

```
struct ByPrice {};
struct ByCustomer {};
struct Order : Link<ByPrice>, Link<ByCustomer> { int id; };

IntrusiveList<Order, ByPrice> price;
IntrusiveList<Order, ByCustomer> customer;
{
    Order o;
    price.push_back(o);
    customer.push_back(o);
    IntrusiveList<Order, ByPrice>::remove(o);
    price.empty()        -> true
    customer.empty()     -> false
}
customer.empty()         -> true
```

# What I will ask

- What happens to the lists if you sort a `std::vector` with such elements?
- One thread goes through a list, and another one destroys an element. Can the destructor help here?
