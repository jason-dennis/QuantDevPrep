#pragma once
#include <cstddef>

class Task {
public:
    static constexpr std::size_t kSize = 48;

    // An empty task
    Task() = default;

    // Stores any function object that can be called without parameters.
    template <class Function>
    Task(Function function) {
        (void)function;
    }

    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    explicit operator bool() const { return false; }

    void operator()() {}
};
