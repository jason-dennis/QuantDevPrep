# The story

The class is right now, but the program still loses devices. The rest of the code uses the numbers of the library directly, and it only works if nothing goes wrong. Here is an old function. It is not in your file.

```
void write_twice(const std::string& first, const std::string& second,
                 const std::vector<std::string>& texts) {
    int a = device::open(first);
    int b = device::open(second);
    if (a == -1 || b == -1) throw std::runtime_error("cannot open");
    for (int i = 0; i <= texts.size(); ++i) {
        if (!device::write(a, texts[i])) return;
        if (!device::write(b, texts[i])) return;
    }
    device::close(a);
    device::close(b);
}
```

# What to build

Write two functions with the help of `Device`:

- `write_twice(first, second, texts)` opens two devices with the names `first` and `second`, in this order. Then it writes each text to the first and to the second device before it goes on with the next text. At the end, both are closed.
- `std::vector<Device> open_all(names)` opens all devices in this order and returns them.

# The rules

- If a device cannot be opened, or a text cannot be written, both functions throw `std::runtime_error`. The old function hid some of these cases.
- No matter how a function ends, every device that it opened is closed exactly once. The only exception are the ones that `open_all` returns.
- If the first device cannot be opened, `write_twice` does not try to open the second one.
- What was written before a mistake stays written.

# Example

```
write_twice("a", "b", {"x", "y"});
device::state().written     -> "0:x 1:x 0:y 1:y "

open_all({"a", "b", ""})    -> throws
device::state().open.size() -> 0
```

# What I will ask

- How many mistakes are in the old function?
- In which order are the two devices closed in your version?
