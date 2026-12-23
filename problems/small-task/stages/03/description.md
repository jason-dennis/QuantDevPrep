# The story

Other teams like your class. One needs a callback that gets a price and returns a decision, another one needs more space. And all of them complain about the error messages of the compiler.

# What to build

A class template that does everything that `Task` did:

```
template <class Signature, std::size_t kSize = 48>
class SmallFunction;

using Task = SmallFunction<void()>;
```

`Signature` is written like in `std::function`: `SmallFunction<int(double, const std::string&)>` is called with a `double` and a `const std::string&` and returns an `int`.

- `operator()` gets the parameters from the signature, passes them on and returns the result.
- `kSize` is the space for the function object in bytes.

# What fits

It must be possible to ask before whether a function object fits. `std::is_constructible_v<SmallFunction<...>, F>` is `true` only if all of this is true:

- An object of the type `F` can be called with the parameters of the signature, and its result can be converted to the result type. If the result type is `void`, every result is fine.
- It is not larger than `kSize` and does not need a larger alignment than `std::max_align_t`.
- Its move constructor is `noexcept`.
- It can be created from what you pass. For example, a lambda with a `std::unique_ptr` can be moved into it, but not copied.

So these conditions belong into a `requires`, not into a `static_assert`.

# The rules

- Parameters are not copied more often than necessary. If the signature has a reference, the function gets this reference. If it has a value, it is moved on. So types that can only be moved work as parameters and results.
- Pointers to member functions work too: `SmallFunction<std::size_t(const std::string&)> f = &std::string::size;`
- An empty `SmallFunction` throws `std::bad_function_call` when it is called.
- Everything from the stages 1 and 2 is still true.

# Example

```
SmallFunction<int(int, int)> add = [](int a, int b) { return a + b; };
add(2, 3)     -> 5

using F = SmallFunction<int(int), 8>;
std::is_constructible_v<F, long (*)(int)>     -> true
std::is_constructible_v<F, std::string>       -> false   // no function
```

# What I will ask

- How would you support `const`, so that a `const SmallFunction` can only store functions that do not change themselves?
- What is the difference to a "function view", which only stores an address? When is that better?
