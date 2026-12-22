#pragma once
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Sheet {
public:
    explicit Sheet(std::string text) : text_(std::move(text)) {
        std::vector<Row> rows = split();
        if (rows.empty()) return;
        header_ = std::move(rows.front());
        rows.erase(rows.begin());
        rows_ = std::move(rows);
    }

    std::size_t row_count() const { return rows_.size(); }

    std::optional<std::size_t> column(std::string_view title) const {
        for (std::size_t i = 0; i < header_.size(); ++i)
            if (view(header_[i]) == title) return i;
        return std::nullopt;
    }

    std::string_view cell(std::size_t row, std::size_t column) const {
        if (row >= rows_.size()) throw std::out_of_range("Sheet: row");
        return column < rows_[row].size() ? view(rows_[row][column]) : std::string_view{};
    }

private:
    // Positions and not views, so that a sheet can be copied and moved.
    struct Range {
        std::size_t begin;
        std::size_t end;
    };
    using Row = std::vector<Range>;

    std::string_view view(Range r) const {
        return std::string_view(text_).substr(r.begin, r.end - r.begin);
    }

    Range trimmed(Range r) const {
        const auto is_space = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
        while (r.begin < r.end && is_space(text_[r.begin])) ++r.begin;
        while (r.begin < r.end && is_space(text_[r.end - 1])) --r.end;
        return r;
    }

    std::vector<Row> split() {
        std::vector<Row> rows;
        bool in_row = false;    // there was a line with %
        bool in_cell = false;
        std::size_t cell_begin = 0;
        const auto end_cell = [&](std::size_t end) {
            if (in_cell) rows.back().push_back(trimmed({cell_begin, end}));
            in_cell = false;
        };
        const auto end_row = [&] {
            if (in_row && rows.back().empty()) rows.pop_back();
        };

        for (std::size_t line = 0; line < text_.size();) {
            std::size_t next = text_.find('\n', line);
            next = next == std::string::npos ? text_.size() : next + 1;
            const bool separators_count = true;
            if (separators_count && text_[line] == '%') {
                end_cell(line);
                end_row();
                rows.emplace_back();
                in_row = true;
            } else if (separators_count && text_[line] == '|' && in_row) {
                end_cell(line);
                in_cell = true;
                cell_begin = line + 1;
            }
            line = next;
        }
        end_cell(text_.size());
        end_row();
        return rows;
    }

    std::string text_;
    Row header_;
    std::vector<Row> rows_;
};
