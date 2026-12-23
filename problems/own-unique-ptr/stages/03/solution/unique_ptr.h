#pragma once
#include <cstddef>
#include <type_traits>
#include <utility>

template <class T>
struct DefaultDelete {
    DefaultDelete() = default;

    template <class U>
        requires std::is_convertible_v<U*, T*>
    DefaultDelete(const DefaultDelete<U>&) {}

    void operator()(T* object) const {
        static_assert(sizeof(T) > 0, "The type must be complete here.");
        delete object;
    }
};

template <class T>
struct DefaultDelete<T[]> {
    void operator()(T* array) const { delete[] array; }
};

template <class T, class Deleter = DefaultDelete<T>>
class UniquePtr {
public:
    UniquePtr() = default;

    // Takes over the object at this address.
    explicit UniquePtr(T* object) : object_(object) {}
    UniquePtr(T* object, Deleter deleter) : object_(object), deleter_(std::move(deleter)) {}

    ~UniquePtr() { reset(); }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept : object_(other.release()), deleter_(std::move(other.deleter_)) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset(other.release());
            deleter_ = std::move(other.deleter_);
        }
        return *this;
    }

    // From a pointer to a derived class
    template <class U, class E>
        requires(!std::is_array_v<U> && std::is_convertible_v<U*, T*> && std::is_constructible_v<Deleter, E &&>)
    UniquePtr(UniquePtr<U, E>&& other) noexcept
        : object_(other.release()), deleter_(std::move(other.get_deleter())) {}

    template <class U, class E>
        requires(!std::is_array_v<U> && std::is_convertible_v<U*, T*> && std::is_assignable_v<Deleter&, E &&>)
    UniquePtr& operator=(UniquePtr<U, E>&& other) noexcept {
        reset(other.release());
        deleter_ = std::move(other.get_deleter());
        return *this;
    }

    T* get() const { return object_; }
    T& operator*() const { return *object_; }
    T* operator->() const { return object_; }
    explicit operator bool() const { return object_ != nullptr; }

    Deleter& get_deleter() { return deleter_; }

    // Gives the object away without deleting it.
    T* release() { return std::exchange(object_, nullptr); }

    // Deletes the old object and takes over a new one.
    void reset(T* object = nullptr) {
        // First store the new address: the destructor of the old object may look at this pointer.
        T* old = std::exchange(object_, object);
        if (old) deleter_(old);
    }

private:
    T* object_ = nullptr;
    [[no_unique_address]] Deleter deleter_{};
};

template <class T, class Deleter>
class UniquePtr<T[], Deleter> {
public:
    UniquePtr() = default;
    explicit UniquePtr(T* array) : array_(array) {}

    ~UniquePtr() { reset(); }

    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept : array_(other.release()), deleter_(std::move(other.deleter_)) {}

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset(other.release());
            deleter_ = std::move(other.deleter_);
        }
        return *this;
    }

    T* get() const { return array_; }
    T& operator[](std::size_t i) const { return array_[i]; }
    explicit operator bool() const { return array_ != nullptr; }
    Deleter& get_deleter() { return deleter_; }

    T* release() { return std::exchange(array_, nullptr); }

    void reset(T* array = nullptr) {
        T* old = std::exchange(array_, array);
        if (old) deleter_(old);
    }

private:
    T* array_ = nullptr;
    [[no_unique_address]] Deleter deleter_{};
};

template <class T, class... Args>
    requires(!std::is_array_v<T>)
UniquePtr<T> make_unique_ptr(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}

// All elements begin with their default value, for example 0.
template <class T>
    requires std::is_array_v<T>
UniquePtr<T> make_unique_ptr(std::size_t count) {
    return UniquePtr<T>(new std::remove_extent_t<T>[count]());
}
