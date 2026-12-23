#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <utility>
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

namespace detail {

// A table with a fixed number of cells
template <class Hash>
class Table {
public:
    struct Cell {
        std::uint64_t key = 0;
        std::uint32_t value = 0;
        bool used = false;
    };

    // cell_count is a power of two, or 0 for a table that is never used.
    explicit Table(std::size_t cell_count = 0) : cells_(cell_count), mask_(cell_count - 1) {}

    std::size_t size() const { return size_; }
    std::size_t cell_count() const { return cells_.size(); }
    const Cell& operator[](std::size_t i) const { return cells_[i]; }

    std::uint32_t* find(std::uint64_t key) {
        if (size_ == 0) return nullptr;
        Cell& cell = cells_[position(key)];
        return cell.used ? &cell.value : nullptr;
    }

    // The key is not there yet.
    void add(std::uint64_t key, std::uint32_t value) {
        cells_[position(key)] = {key, value, true};
        ++size_;
    }

    bool erase(std::uint64_t key) {
        if (size_ == 0) return false;
        const std::size_t i = position(key);
        if (!cells_[i].used) return false;
        erase_at(i);
        return true;
    }

    void erase_at(std::size_t hole) {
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
    }

private:
    std::size_t position(std::uint64_t key) const {
        std::size_t i = Hash{}(key) & mask_;
        while (cells_[i].used && cells_[i].key != key) i = (i + 1) & mask_;
        return i;
    }

    std::vector<Cell> cells_;
    std::size_t mask_;
    std::size_t size_ = 0;
};

}  // namespace detail

template <class Hash = MixHash>
class FlatMap {
public:
    // Returns false if the key is already there.
    bool insert(std::uint64_t key, std::uint32_t value) {
        if (find(key)) return false;
        if (2 * (table_.size() + 1) > table_.cell_count()) {
            // The old table is always empty by now, see kSteps.
            old_ = std::exchange(table_, detail::Table<Hash>(std::max<std::size_t>(16, 2 * table_.cell_count())));
            next_ = 0;
        }
        move_some();
        table_.add(key, value);
        return true;
    }

    // The address of the value, or nullptr
    std::uint32_t* find(std::uint64_t key) {
        if (std::uint32_t* value = table_.find(key)) return value;
        return old_.find(key);
    }

    bool erase(std::uint64_t key) { return table_.erase(key) || old_.erase(key); }

    std::size_t size() const { return table_.size() + old_.size(); }

private:
    // One step moves one entry or skips one empty cell. An old table with n cells
    // has at most n / 2 entries, so it needs at most 1.5 n steps. The new table has
    // room for n / 2 more entries. So 4 steps for each new one are enough.
    static constexpr int kSteps = 4;

    void move_some() {
        for (int step = 0; step < kSteps && old_.size() > 0; ++step) {
            const auto cell = old_[next_];
            if (cell.used) {
                // Another entry can move into this cell, so next_ stays.
                old_.erase_at(next_);
                table_.add(cell.key, cell.value);
            } else {
                ++next_;
            }
        }
        if (old_.size() == 0 && old_.cell_count() > 0) old_ = detail::Table<Hash>();
    }

    detail::Table<Hash> table_;
    detail::Table<Hash> old_;  // entries that have not been moved yet
    std::size_t next_ = 0;     // all cells of old_ before this one are empty
};
