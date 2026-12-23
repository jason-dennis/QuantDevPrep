# The story

The tasks have to wait in a `std::vector` or in a queue. For that, it must be possible to move them. A `std::vector` moves all its elements when it grows.

# What to build

- `Task(Task&& other)` moves the function object of `other` into the new task.
- `operator=(Task&& other)` first destroys the function object that the task has now, and then takes the one of `other`.

After moving, `other` is empty.

# The rules

- Both are `noexcept`. So the function object must have a move constructor that is `noexcept`. If not, the program must not compile.
- It is not enough to copy the bytes. A `std::string` or another object can contain an address that points into itself. Use the move constructor of the function object.
- Every function object that was created is destroyed exactly once.
- If a task is moved to itself, nothing happens.
- An empty task can be moved too.
- A task still cannot be copied, and it never asks for memory.

# Example

```
std::vector<Task> tasks;
int sum = 0;
for (int i = 1; i <= 100; ++i)
    tasks.push_back([&sum, i] { sum += i; });
for (Task& t : tasks) t();        // sum is 5050

Task a = std::move(tasks[0]);
bool(tasks[0])                    -> false
```

# What I will ask

- Why does `std::vector` copy its elements when it grows if the move constructor is not `noexcept`? And what does it do with your class?
- A task is stored inside another task. Does this work?
