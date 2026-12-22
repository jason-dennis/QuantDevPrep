#pragma once
#include <cstddef>

template <class T, std::size_t N>
class SmallVector {
    static_assert(N > 0);

public:
    SmallVector() = default;
    SmallVector(const SmallVector&) = delete;
    SmallVector& operator=(const SmallVector&) = delete;

    void push_back(const T& value) { (void)value; }
    void push_back(T&& value) { (void)value; }
    void pop_back() {}
    void clear() {}

    T& operator[](std::size_t i) { return begin()[i]; }
    const T& operator[](std::size_t i) const { return begin()[i]; }

    T* begin() { return nullptr; }
    T* end() { return begin() + size(); }
    const T* begin() const { return nullptr; }
    const T* end() const { return begin() + size(); }

    std::size_t size() const { return 0; }
    std::size_t capacity() const { return N; }
    bool is_inline() const { return true; }
};
