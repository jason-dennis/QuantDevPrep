#pragma once
#include <array>
#include <cstddef>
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

    int shortest() const {
        if (start_ == -1) return -1;
        // A state is a cell and whether the alarm is off.
        std::vector<int> steps(cells_.size() * 2, -1);
        std::vector<std::size_t> queue{static_cast<std::size_t>(start_) * 2};
        steps[queue[0]] = 0;
        for (std::size_t i = 0; i < queue.size(); ++i) {
            const std::size_t state = queue[i];
            for (const Move& move : kMoves) {
                const int cell = neighbor(static_cast<int>(state / 2), move);
                if (cell == -1) continue;
                const Cell& target = cells_[static_cast<std::size_t>(cell)];
                if (target.is_exit) return steps[state] + 1;
                bool off = state % 2 == 1;
                if (target.blocked || (target.lit && !off)) continue;
                off = off || target.button;
                const std::size_t next = static_cast<std::size_t>(cell) * 2 + (off ? 1 : 0);
                if (steps[next] != -1) continue;
                steps[next] = steps[state] + 1;
                queue.push_back(next);
            }
        }
        return -1;
    }

private:
    struct Move {
        int down;
        int right;
        char letter;
    };
    static constexpr std::array<Move, 4> kMoves{{{1, 0, 'D'}, {0, -1, 'L'}, {0, 1, 'R'}, {-1, 0, 'U'}}};

    struct Cell {
        bool blocked = false;
        bool is_exit = false;
        bool lit = false;
        bool button = false;
    };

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
        if (symbol == 'a') cell.button = true;
        if (!is_laser(symbol)) return;
        for (const Move& move : kMoves)
            for (int next = neighbor(index(r, c), move); next != -1; next = neighbor(next, move)) {
                if (map[static_cast<std::size_t>(next / columns_)][static_cast<std::size_t>(next % columns_)] == '#') break;
                cells_[static_cast<std::size_t>(next)].lit = true;
            }
    }

    int rows_;
    int columns_;
    std::vector<Cell> cells_;
    int start_ = -1;
};

}  // namespace detail

inline int shortest_route(const std::vector<std::string>& map) { return detail::Warehouse(map).shortest(); }
