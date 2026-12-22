#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>

// Identifies one object in the map. A handle that was created with Handle{} is never valid.
struct Handle {
    std::uint32_t index = 0;       // the number of the slot
    std::uint32_t generation = 0;  // differs for every object that uses this slot

    friend bool operator==(const Handle&, const Handle&) = default;
};

template <class T>
class SlotMap {
public:
    // Stores the value and returns its handle.
    Handle insert(T value) {
        (void)value;
        return {};
    }

    // Removes the object. Returns false if the handle is not valid any more.
    bool erase(Handle handle) {
        (void)handle;
        return false;
    }

    // The object of this handle, or nullptr if it was erased.
    T* get(Handle handle) {
        (void)handle;
        return nullptr;
    }

    // The number of objects in the map.
    std::size_t size() const { return 0; }
};
