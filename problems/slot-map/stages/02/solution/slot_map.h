#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

struct Handle {
    std::uint32_t index = 0;
    std::uint32_t generation = 0;  // 0 is never given out

    friend bool operator==(const Handle&, const Handle&) = default;
};

template <class T>
class SlotMap {
public:
    Handle insert(T value) {
        if (free_.empty()) {
            free_.push_back(static_cast<std::uint32_t>(slots_.size()));
            slots_.push_back({0, 1});
        }
        const std::uint32_t index = free_.back();
        values_.push_back(std::move(value));
        owners_.push_back(index);
        free_.pop_back();
        Slot& slot = slots_[index];
        slot.position = static_cast<std::uint32_t>(values_.size() - 1);
        return {index, slot.generation};
    }

    bool erase(Handle handle) {
        if (!get(handle)) return false;
        Slot& slot = slots_[handle.index];
        const std::uint32_t position = slot.position;
        if (position + 1 != values_.size()) {
            // The last value fills the gap, so the values stay together.
            values_[position] = std::move(values_.back());
            owners_[position] = owners_.back();
            slots_[owners_[position]].position = position;
        }
        values_.pop_back();
        owners_.pop_back();
        ++slot.generation;  // old handles no longer match
        free_.push_back(handle.index);
        return true;
    }

    T* get(Handle handle) {
        if (handle.index >= slots_.size()) return nullptr;
        const Slot& slot = slots_[handle.index];
        return slot.generation == handle.generation ? &values_[slot.position] : nullptr;
    }

    std::size_t size() const { return values_.size(); }

    std::span<T> values() { return values_; }

    void reserve(std::size_t count) {
        slots_.reserve(count);
        free_.reserve(count);
        values_.reserve(count);
        owners_.reserve(count);
    }

private:
    struct Slot {
        std::uint32_t position;    // where the value is, if the slot is in use
        std::uint32_t generation;  // of the current or the next user
    };

    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_;
    std::vector<T> values_;              // without gaps
    std::vector<std::uint32_t> owners_;  // the slot of each value
};
