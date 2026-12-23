#pragma once
#include <cstddef>

// Every element inherits from this class.
class Link {
public:
    // Whether the element is in a list now
    bool is_linked() const { return false; }
};

template <class T>
class IntrusiveList {
public:
    void push_front(T& element) { (void)element; }
    void push_back(T& element) { (void)element; }
    static void remove(T& element) { (void)element; }

    T* front() const { return nullptr; }
    T* back() const { return nullptr; }
    bool empty() const { return true; }

    // Removes all elements. They are not destroyed.
    void clear() {}
};
