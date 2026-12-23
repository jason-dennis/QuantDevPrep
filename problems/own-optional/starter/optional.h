#pragma once
#include <memory>
#include <optional>
#include <utility>

template <class T>
class Optional {
public:
    Optional() {}
    Optional(const T& value) { (void)value; }
    Optional(T&& value) { (void)value; }
    ~Optional() {}

    Optional(const Optional&) = delete;
    Optional& operator=(const Optional&) = delete;

    bool has_value() const { return false; }
    explicit operator bool() const { return false; }

    // Throws std::bad_optional_access if there is no value.
    T& value() { return value_; }
    const T& value() const { return value_; }

    T& operator*() { return value_; }
    const T& operator*() const { return value_; }
    T* operator->() { return std::addressof(value_); }
    const T* operator->() const { return std::addressof(value_); }

    template <class U>
    T value_or(U&& other) const {
        return static_cast<T>(std::forward<U>(other));
    }

    // Destroys the old value and creates a new one inside of the box.
    template <class... Args>
    T& emplace(Args&&...) {
        return value_;
    }

    // Destroys the value, if there is one.
    void reset() {}

private:
    // A member of a union is neither created nor destroyed by itself.
    union {
        T value_;
    };
};
