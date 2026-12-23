#pragma once
#include <cstddef>
#include <cstdint>

// Mixes the bits, so that similar numbers get very different results.
struct MixHash {
    std::uint64_t operator()(std::uint64_t key) const {
        key ^= key >> 33;
        key *= 0xff51afd7ed558ccdULL;
        key ^= key >> 33;
        key *= 0xc4ceb9fe1a85ec53ULL;
        return key ^ (key >> 33);
    }
};

template <class Hash = MixHash>
class FlatMap {
public:
    // Never has more than max_entries entries
    explicit FlatMap(std::size_t max_entries) { (void)max_entries; }

    // Returns false if the key is already there or the map is full.
    bool insert(std::uint64_t key, std::uint32_t value) {
        (void)key;
        (void)value;
        return false;
    }

    // The address of the value, or nullptr
    std::uint32_t* find(std::uint64_t key) {
        (void)key;
        return nullptr;
    }

    std::size_t size() const { return 0; }
};
