#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>

struct Handle {
    std::uint32_t index = 0;
    std::uint32_t generation = 0;

    friend bool operator==(const Handle&, const Handle&) = default;
};

template <class T>
class SlotMap {
public:
    Handle insert(T value) {
        (void)value;
        return {};
    }

    bool erase(Handle handle) {
        (void)handle;
        return false;
    }

    T* get(Handle handle) {
        (void)handle;
        return nullptr;
    }

    std::size_t size() const { return 0; }
};
