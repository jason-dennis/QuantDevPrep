#pragma once

template <class T>
class SharedPtr {
public:
    SharedPtr() = default;

    // Takes over the object at this address.
    template <class U>
    explicit SharedPtr(U* object) {
        (void)object;
    }

    // From a pointer to a derived class
    template <class U>
    SharedPtr(const SharedPtr<U>& other) {
        (void)other;
    }

    T* get() const { return nullptr; }
    T& operator*() const { return *get(); }
    T* operator->() const { return get(); }
    explicit operator bool() const { return false; }

    // How many pointers own the object now
    long use_count() const { return 0; }

    // Makes this pointer empty.
    void reset() {}
};
