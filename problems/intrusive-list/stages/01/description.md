# The story

All open orders are objects that already exist somewhere. We want to keep them in a list, in the order of their arrival. When an order is cancelled, we have the order in our hands, and it must leave the list immediately. A `std::list` needs new memory for every element, and to remove one, you first have to find it.

In an intrusive list, every element contains the links to its two neighbors. So the list needs no memory at all, and an element can be removed without searching.

# What to build

- `Link` is a class from which every element inherits. It contains the two addresses. A new `Link` is not in any list.
- `is_linked()` is a method of `Link` and returns whether the element is in a list now.

And the class template `IntrusiveList<T>`. `T` inherits publicly from `Link`.

- `IntrusiveList()` creates an empty list.
- `push_front(element)` and `push_back(element)` put an element at the beginning or at the end. If it is already in a list, in this one or in another one, it leaves its old place first.
- `remove(element)` takes the element out of its list. If it is not in a list, nothing happens. This method is `static`, because it does not need to know the list.
- `front()` and `back()` return the address of the first and of the last element, or `nullptr` if the list is empty.
- `empty()` returns whether the list is empty.
- `clear()` removes all elements.

# The rules

- The elements do not belong to the list. It never creates, copies or destroys one.
- When the list is destroyed, all its elements are removed first. After that, `is_linked()` is `false` for each of them.
- All methods except for `clear` and the destructor take constant time. The list never asks for memory.
- Neither a list nor a `Link` can be copied.
- In this stage, no element is destroyed while it is in a list.

# Example

```
struct Order : Link { int id; };
Order a, b, c;                       // ids 1, 2, 3
IntrusiveList<Order> list;
list.push_back(a);
list.push_back(b);
list.push_front(c);                  // c a b
IntrusiveList<Order>::remove(a);     // c b
a.is_linked()                        -> false
list.front()->id                     -> 3
list.push_back(c);                   // b c
```

# What I will ask

- What are the disadvantages of an intrusive list compared to a `std::list`?
- Why is there no method `size()`? What would it cost?
