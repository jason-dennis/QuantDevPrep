# The story

Not every resource has its own class. Sometimes you have to undo something only once: delete a temporary file, reset a variable, or close a few devices. For these cases, we want a small tool that calls a function at the end of the block, no matter whether the block ends normally, with a `return` or with an exception.

# What to build

- A class template `AtExit<Function>`. `AtExit guard(function);` stores the function. The destructor calls it once.
- `guard.cancel()` means that the function will not be called any more.
- `std::vector<int> open_all_numbers(names)` does the same as `open_all`, but returns the numbers of the library. The caller has to close them. Use your `AtExit` for it.

# The rules for `AtExit`

- Several guards in one block call their functions in the reverse order.
- A guard can be neither copied nor moved. Otherwise the function could be called twice.
- The function does not throw.
- If somebody writes `AtExit(function);` without a name, the guard is destroyed immediately. This is a frequent mistake. The compiler should warn about it.

# The rules for `open_all_numbers`

- If a device cannot be opened, it throws `std::runtime_error`, and all devices that it has already opened are closed.
- Otherwise, all of them stay open.

# Example

```
int depth = 0;
{
    ++depth;
    AtExit guard([&] { --depth; });
    // ... many ways out
}
depth                             -> 0

open_all_numbers({"a", "b"})      -> {0, 1}
```

# What I will ask

- What happens if the function throws while another exception is already on its way?
- When is a real class such as `Device` better than a guard?
