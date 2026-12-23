#pragma once
#include <concepts>
#include <cstddef>
#include <functional>
#include <new>
#include <type_traits>
#include <utility>

template <class Signature, std::size_t kSize = 48>
class SmallFunction;

template <class Result, class... Args, std::size_t kSize>
class SmallFunction<Result(Args...), kSize> {
public:
    // An empty function
    SmallFunction() = default;

    // Stores any function object that fits and can be called with these parameters.
    template <class F, class Function = std::decay_t<F>>
        requires(!std::is_same_v<Function, SmallFunction> && std::is_invocable_r_v<Result, Function&, Args...> &&
                 std::is_constructible_v<Function, F> && std::is_nothrow_move_constructible_v<Function> &&
                 sizeof(Function) <= kSize && alignof(Function) <= alignof(std::max_align_t))
    SmallFunction(F&& function) {
        ::new (static_cast<void*>(storage_)) Function(std::forward<F>(function));
        actions_ = &kActionsFor<Function>;
    }

    ~SmallFunction() { reset(); }

    SmallFunction(SmallFunction&& other) noexcept { take(other); }

    SmallFunction& operator=(SmallFunction&& other) noexcept {
        if (this != &other) {
            reset();
            take(other);
        }
        return *this;
    }

    explicit operator bool() const { return actions_ != nullptr; }

    Result operator()(Args... args) {
        if (!actions_) throw std::bad_function_call();
        return actions_->call(storage_, std::forward<Args>(args)...);
    }

private:
    // What we have to know about a type after we have forgotten it.
    struct Actions {
        Result (*call)(void*, Args&&...);
        void (*destroy)(void*);
        void (*move)(void* from, void* to);  // and destroys the old one
    };

    template <class Function>
    static Function& get(void* storage) {
        return *std::launder(static_cast<Function*>(storage));
    }

    template <class Function>
    static Result call(void* storage, Args&&... args) {
        if constexpr (std::is_void_v<Result>)
            std::invoke(get<Function>(storage), std::forward<Args>(args)...);
        else
            return std::invoke(get<Function>(storage), std::forward<Args>(args)...);
    }

    template <class Function>
    static constexpr Actions kActionsFor{
        &call<Function>,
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

    void take(SmallFunction& other) {
        actions_ = std::exchange(other.actions_, nullptr);
        if (actions_) actions_->move(other.storage_, storage_);
    }

    alignas(std::max_align_t) std::byte storage_[kSize];
    const Actions* actions_ = nullptr;  // nullptr for an empty function
};

using Task = SmallFunction<void()>;
