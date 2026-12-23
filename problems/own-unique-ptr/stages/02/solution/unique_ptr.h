#pragma once
#include <cstddef>
#include <utility>

template <class T>
struct DefaultDelete {
    void operator()(T* object) const {
        static_assert(sizeof(T) > 0, "The type must be complete here.");
        delete object;
    }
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

template <class T, class... Args>
UniquePtr<T> make_unique_ptr(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}
