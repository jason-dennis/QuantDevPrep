#pragma once
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

template <class T>
class Optional {
public:
    Optional() {}

    Optional(const T& value) { emplace(value); }
    Optional(T&& value) { emplace(std::move(value)); }

    ~Optional() { reset(); }

    Optional(const Optional&) = delete;
    Optional& operator=(const Optional&) = delete;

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

private:
    // A member of a union is neither created nor destroyed by itself.
    union {
        T value_;
    };
    bool full_ = false;
};
