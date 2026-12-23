#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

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
    explicit FlatMap(std::size_t max_entries)
        : max_entries_(max_entries), cells_(std::bit_ceil(2 * max_entries + 1)), mask_(cells_.size() - 1) {}

    // Returns false if the key is already there or the map is full.
    bool insert(std::uint64_t key, std::uint32_t value) {
        Cell& cell = cells_[position(key)];
        if (cell.used || size_ == max_entries_) return false;
        cell = {key, value, true};
        ++size_;
        return true;
    }

    // The address of the value, or nullptr
    std::uint32_t* find(std::uint64_t key) {
        Cell& cell = cells_[position(key)];
        return cell.used ? &cell.value : nullptr;
    }

    bool erase(std::uint64_t key) {
        std::size_t hole = position(key);
        if (!cells_[hole].used) return false;
        // Every later entry of this group may move into the hole, unless it would
        // then be in front of the place where its search begins.
        for (std::size_t i = (hole + 1) & mask_; cells_[i].used; i = (i + 1) & mask_) {
            const std::size_t home = Hash{}(cells_[i].key) & mask_;
            if (((i - home) & mask_) < ((i - hole) & mask_)) continue;
            cells_[hole] = cells_[i];
            hole = i;
        }
        cells_[hole].used = false;
        --size_;
        return true;
    }

    std::size_t size() const { return size_; }

private:
    struct Cell {
        std::uint64_t key = 0;
        std::uint32_t value = 0;
        bool used = false;
    };

    // The cell with this key, or the empty one where it would be.
    // At least half of all cells are empty, so this always ends.
    std::size_t position(std::uint64_t key) const {
        std::size_t i = Hash{}(key) & mask_;
        while (cells_[i].used && cells_[i].key != key) i = (i + 1) & mask_;
        return i;
    }

    std::size_t max_entries_;
    std::size_t size_ = 0;
    std::vector<Cell> cells_;
    std::size_t mask_;
};
