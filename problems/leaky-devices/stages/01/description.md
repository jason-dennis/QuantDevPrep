# The story

A program controls devices with the library of a manufacturer. The library has only simple functions: `open` returns a number, and `close` needs this number. A colleague has written a class around it, so that nobody forgets to close a device. But the program stops after a few hours: "cannot open". And sometimes, a device is suddenly closed while somebody still uses it.

# What is already there

- `support/device_api.h` is the library. Read it carefully, but do not change it.
- The class `Device` in your file. It has several mistakes. Find them and repair them.

# What the class should do

- `Device(name)` opens a device. If this does not work, it throws `std::runtime_error`, and nothing stays open.
- The destructor closes the device if it is still open.
- A device can be moved. After that, the target has the open device, and the source is not open any more. If the target had an open device before, that one is closed. Moving a device to itself changes nothing.
- A device cannot be copied.
- `write(text)` writes a text. If this does not work, it throws `std::runtime_error`. The device stays open.
- `close()` closes the device now. Calling it again does nothing.
- `is_open()` returns whether the device is open.
- `number()` returns the number of the open device.

# The rules

- For every device that was opened, `device::close` is called exactly once, with the right number.
- `device::close` is never called with a wrong number. The library counts this in `wrong_closes`. In a real program, you could close the device of somebody else.
- The names of the methods stay the same.

# Example

```
{
    Device a("printer");
    a.number()            -> 0
    Device b = std::move(a);
    a.is_open()           -> false
    b.write("hi");
}
device::state().open.size()       -> 0
device::state().wrong_closes      -> 0
```

# What I will ask

- How many mistakes did you find? Which of them can be seen only if two things happen together?
- Which tool or which compiler warning would have found them?
