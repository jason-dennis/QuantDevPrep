#pragma once
#include <cstddef>

template <class T>
class KitchenPass {
public:
    // There is room for this number of dishes. At least 1.
    explicit KitchenPass(std::size_t capacity) { (void)capacity; }

    // Waits until there is room.
    void push(T dish) { (void)dish; }

    // Waits until there is a dish. The oldest one comes first.
    T pop() { return T{}; }

    std::size_t size() const { return 0; }
};
