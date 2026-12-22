#pragma once
#include <cstddef>

// T: the type of the elements
// N: how many elements fit inside the object, without heap memory
template <class T, std::size_t N>
class SmallVector {
    static_assert(N > 0);

public:
    SmallVector() = default;
    SmallVector(const SmallVector&) = delete;
    SmallVector& operator=(const SmallVector&) = delete;

    void push_back(const T& value) { (void)value; }
    void push_back(T&& value) { (void)value; }
    // Never called on an empty vector.
    void pop_back() {}
    void clear() {}

    T& operator[](std::size_t i) { return begin()[i]; }
    const T& operator[](std::size_t i) const { return begin()[i]; }

    T* begin() { return nullptr; }
    T* end() { return begin() + size(); }
    const T* begin() const { return nullptr; }
    const T* end() const { return begin() + size(); }

    std::size_t size() const { return 0; }
    // How many elements fit without new memory.
    std::size_t capacity() const { return N; }
    // true if the elements are inside this object, false if they are on the heap.
    bool is_inline() const { return true; }
};
