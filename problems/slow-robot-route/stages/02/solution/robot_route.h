#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace detail {

class Warehouse {
public:
    explicit Warehouse(const std::vector<std::string>& map)
        : rows_(static_cast<int>(map.size())),
          columns_(rows_ == 0 ? 0 : static_cast<int>(map[0].size())),
          cells_(static_cast<std::size_t>(rows_ * columns_)) {
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < columns_; ++c) read(map, r, c);
    }

    std::optional<std::string> shortest() const {
        if (start_ == -1) return std::nullopt;
        // A state is a cell and the set of lasers that are off, one bit for each.
        // The letters are tried in alphabetical order. That is why the first way
        // that reaches a state is also the first one in the alphabet.
        std::vector<From> from(cells_.size() * kSets);
        std::vector<std::size_t> queue{static_cast<std::size_t>(start_) * kSets};
        from[queue[0]].letter = 'S';
        for (std::size_t i = 0; i < queue.size(); ++i) {
            const std::size_t state = queue[i];
            for (const Move& move : kMoves) {
                const int cell = neighbor(static_cast<int>(state / kSets), move);
                if (cell == -1) continue;
                const Cell& target = cells_[static_cast<std::size_t>(cell)];
                if (target.is_exit) return way_to(state, from) + move.letter;
                const auto off = static_cast<unsigned>(state % kSets);
                if (target.blocked || (target.lit & ~off) != 0) continue;
                const std::size_t next = static_cast<std::size_t>(cell) * kSets + (off | target.button);
                if (from[next].letter != 0) continue;
                from[next] = {static_cast<std::uint32_t>(state), move.letter};
                queue.push_back(next);
            }
        }
        return std::nullopt;
    }

private:
    struct Move {
        int down;
        int right;
        char letter;
    };
    static constexpr std::array<Move, 4> kMoves{{{1, 0, 'D'}, {0, -1, 'L'}, {0, 1, 'R'}, {-1, 0, 'U'}}};
    static constexpr std::size_t kSets = 2;  // one laser: on or off

    struct Cell {
        bool blocked = false;
        bool is_exit = false;
        unsigned lit = 0;     // one bit for every laser that reaches this cell
        unsigned button = 0;  // the bit of the laser that it switches off
    };

    struct From {
        std::uint32_t state = 0;
        char letter = 0;  // 0: never reached
    };

    static std::string way_to(std::size_t state, const std::vector<From>& from) {
        std::string letters;
        for (; from[state].letter != 'S'; state = from[state].state) letters += from[state].letter;
        std::reverse(letters.begin(), letters.end());
        return letters;
    }

    int index(int r, int c) const { return r * columns_ + c; }

    int neighbor(int cell, const Move& move) const {
        const int r = cell / columns_ + move.down;
        const int c = cell % columns_ + move.right;
        return r < 0 || c < 0 || r >= rows_ || c >= columns_ ? -1 : index(r, c);
    }

    static bool is_laser(char symbol) { return symbol >= '1' && symbol <= '8'; }

    void read(const std::vector<std::string>& map, int r, int c) {
        const char symbol = map[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
        Cell& cell = cells_[static_cast<std::size_t>(index(r, c))];
        cell.blocked = symbol == '#' || is_laser(symbol);
        cell.is_exit = symbol == 'E';
        if (symbol == 'S') start_ = index(r, c);
        if (symbol >= 'a' && symbol <= 'h') cell.button = 1u << (symbol - 'a');
        if (!is_laser(symbol)) return;
        for (const Move& move : kMoves)
            for (int next = neighbor(index(r, c), move); next != -1; next = neighbor(next, move)) {
                if (map[static_cast<std::size_t>(next / columns_)][static_cast<std::size_t>(next % columns_)] == '#') break;
                cells_[static_cast<std::size_t>(next)].lit |= 1u << (symbol - '1');
            }
    }

    int rows_;
    int columns_;
    std::vector<Cell> cells_;
    int start_ = -1;
};

}  // namespace detail

// The moves of the shortest way, or nullopt if there is none
inline std::optional<std::string> route(const std::vector<std::string>& map) {
    return detail::Warehouse(map).shortest();
}

inline int shortest_route(const std::vector<std::string>& map) {
    const std::optional<std::string> way = route(map);
    return way ? static_cast<int>(way->size()) : -1;
}
