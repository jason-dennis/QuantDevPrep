#pragma once
#include <cstddef>
#include <functional>
#include <new>
#include <type_traits>
#include <utility>

class Task {
public:
    static constexpr std::size_t kSize = 48;

    // An empty task
    Task() = default;

    // Stores any function object that can be called without parameters.
    template <class Function>
        requires(!std::is_same_v<Function, Task>)
    Task(Function function) : actions_(&kActionsFor<Function>) {
        static_assert(sizeof(Function) <= kSize, "This function object is too large for a Task.");
        static_assert(alignof(Function) <= alignof(std::max_align_t));
        static_assert(std::is_nothrow_move_constructible_v<Function>);
        ::new (static_cast<void*>(storage_)) Function(std::move(function));
    }

    ~Task() { reset(); }

    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    Task(Task&& other) noexcept { take(other); }

    Task& operator=(Task&& other) noexcept {
        if (this != &other) {
            reset();
            take(other);
        }
        return *this;
    }

    explicit operator bool() const { return actions_ != nullptr; }

    void operator()() {
        if (!actions_) throw std::bad_function_call();
        actions_->call(storage_);
    }

private:
    // What we have to know about a type after we have forgotten it.
    struct Actions {
        void (*call)(void*);
        void (*destroy)(void*);
        void (*move)(void* from, void* to);  // and destroys the old one
    };

    template <class Function>
    static Function& get(void* storage) {
        return *std::launder(static_cast<Function*>(storage));
    }

    template <class Function>
    static constexpr Actions kActionsFor{
        [](void* storage) { get<Function>(storage)(); },
        [](void* storage) { get<Function>(storage).~Function(); },
        [](void* from, void* to) {
            Function& function = get<Function>(from);
            ::new (to) Function(std::move(function));
            function.~Function();
        },
    };

    void reset() {
        if (actions_) actions_->destroy(storage_);
        actions_ = nullptr;
    }

    void take(Task& other) {
        actions_ = std::exchange(other.actions_, nullptr);
        if (actions_) actions_->move(other.storage_, storage_);
    }

    alignas(std::max_align_t) std::byte storage_[kSize];
    const Actions* actions_ = nullptr;  // nullptr for an empty task
};
