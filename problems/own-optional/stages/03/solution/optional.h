#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

template <class T>
class Optional {
public:
    using value_type = T;

    Optional() {}

    Optional(const T& value) { emplace(value); }
    Optional(T&& value) { emplace(std::move(value)); }

    ~Optional() { reset(); }

    Optional(const Optional& other) {
        if (other.full_) emplace(other.value_);
    }

    Optional(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        if (other.full_) emplace(std::move(other.value_));
    }

    Optional& operator=(const Optional& other) {
        assign(other);
        return *this;
    }

    Optional& operator=(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                   std::is_nothrow_move_assignable_v<T>) {
        assign(std::move(other));
        return *this;
    }

    bool has_value() const { return full_; }
    explicit operator bool() const { return full_; }

    // Throws std::bad_optional_access if there is no value.
    T& value() {
        if (!full_) throw std::bad_optional_access();
        return value_;
    }
    const T& value() const {
        if (!full_) throw std::bad_optional_access();
        return value_;
    }

    T& operator*() { return value_; }
    const T& operator*() const { return value_; }
    T* operator->() { return std::addressof(value_); }
    const T* operator->() const { return std::addressof(value_); }

    template <class U>
    T value_or(U&& other) const {
        return full_ ? value_ : static_cast<T>(std::forward<U>(other));
    }

    // Destroys the old value and creates a new one inside of the box.
    template <class... Args>
    T& emplace(Args&&... args) {
        reset();
        std::construct_at(std::addressof(value_), std::forward<Args>(args)...);
        full_ = true;  // only now, because the constructor can throw
        return value_;
    }

    // Destroys the value, if there is one.
    void reset() {
        if (!full_) return;
        full_ = false;
        std::destroy_at(std::addressof(value_));
    }

    friend bool operator==(const Optional& a, const Optional& b) {
        return a.full_ == b.full_ && (!a.full_ || a.value_ == b.value_);
    }

    // function(value) in a new box, or an empty one
    template <class F>
    auto transform(F&& function) const& {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, const T&>>;
        return full_ ? Optional<Result>(std::invoke(std::forward<F>(function), value_)) : Optional<Result>();
    }
    template <class F>
    auto transform(F&& function) && {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, T&&>>;
        return full_ ? Optional<Result>(std::invoke(std::forward<F>(function), std::move(value_))) : Optional<Result>();
    }

    // function(value), which returns a box itself, or an empty one
    template <class F>
    auto and_then(F&& function) const& {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, const T&>>;
        return full_ ? std::invoke(std::forward<F>(function), value_) : Result();
    }
    template <class F>
    auto and_then(F&& function) && {
        using Result = std::remove_cvref_t<std::invoke_result_t<F, T&&>>;
        return full_ ? std::invoke(std::forward<F>(function), std::move(value_)) : Result();
    }

    // This box, or the one that function() returns if this one is empty
    template <class F>
    Optional or_else(F&& function) const& {
        return full_ ? *this : std::invoke(std::forward<F>(function));
    }
    template <class F>
    Optional or_else(F&& function) && {
        return full_ ? std::move(*this) : std::invoke(std::forward<F>(function));
    }

private:
    template <class Other>
    void assign(Other&& other) {
        if (full_ && other.full_)
            value_ = std::forward<Other>(other).value_;
        else if (other.full_)
            emplace(std::forward<Other>(other).value_);
        else
            reset();
    }

    // A member of a union is neither created nor destroyed by itself.
    union {
        T value_;
    };
    bool full_ = false;
};
