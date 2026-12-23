#pragma once
#include <type_traits>

template <class T>
class LatestValue {
    static_assert(std::is_trivially_copyable_v<T>);

public:
    explicit LatestValue(const T& first) { (void)first; }

    // Only one thread calls this. It never waits.
    void store(const T& value) { (void)value; }

    // Any number of threads can call this.
    T load() const { return T{}; }
};
