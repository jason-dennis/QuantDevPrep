# The story

Our program has a list of things to do. Each one is a small lambda, and each lambda has its own type, so they cannot be in the same container. `std::function` solves this, but it may ask for memory whenever a lambda has captured too much. On the fast path of a trading program, this is not allowed. We want a type that has a fixed amount of space inside, and uses only that.

# What to build

Write the class `Task`. It has room for a function object with up to `kSize` = 48 bytes.

- `Task()` creates an empty task.
- `Task(function)` stores a function object, for example a lambda. It can be called without parameters. If it returns something, this is ignored.
- `operator bool` returns whether the task is not empty.
- `operator()` calls the stored function. If the task is empty, it throws `std::bad_function_call`.
- The destructor destroys the stored function object, and with it everything that it has captured.

# The rules

- `Task` never asks for memory. The function object is a part of the task itself. What the lambda does is its own business.
- If the function object is larger than 48 bytes, or needs a larger alignment than `std::max_align_t`, the program must not compile. The tests cannot check this in this stage, but I will look at it.
- A function object can have a state. If a lambda counts its own calls, the next call sees the new number.
- Function objects that can only be moved, such as a lambda with a `std::unique_ptr`, work too.
- In this stage, a task cannot be copied or moved.
- If the constructor of the function object throws, nothing is leaked.
- No `virtual` in the function objects: normal lambdas have to work.

# Example

```
int sum = 0;
Task task([&sum] { sum += 5; });
task();
task();              // sum is 10
Task empty;
bool(empty)          -> false
empty()              -> throws std::bad_function_call
```

# What I will ask

- After the constructor, nobody knows the type of the lambda any more. How do you still call the right code?
- What is the cost of one call compared to a direct call?
