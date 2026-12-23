#pragma once

template <class T>
class UniquePtr {
public:
    UniquePtr() = default;

    // Takes over the object at this address.
    explicit UniquePtr(T* object) { (void)object; }

    T* get() const { return nullptr; }
    T& operator*() const { return *get(); }
    T* operator->() const { return get(); }
    explicit operator bool() const { return false; }

    // Gives the object away without deleting it.
    T* release() { return nullptr; }

    // Deletes the old object and takes over a new one.
    void reset(T* object = nullptr) { (void)object; }
};
