#pragma once
#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Tag {
    std::string_view kind;
    std::string_view body;
};

struct Mistake {
    std::size_t line;
    std::size_t column;
    char symbol;

    bool operator==(const Mistake&) const = default;
};

namespace detail {

inline constexpr std::size_t kNone = static_cast<std::size_t>(-1);

// For every bracket the position of its partner, and kNone for all other
// characters and for brackets without a partner.
inline std::vector<std::size_t> match_brackets(std::string_view text) {
    std::vector<std::size_t> partner(text.size(), kNone);
    std::vector<std::size_t> open;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '[') {
            open.push_back(i);
        } else if (text[i] == ']' && !open.empty()) {
            partner[i] = open.back();
            partner[open.back()] = i;
            open.pop_back();
        }
    }
    return partner;
}

// The tag between these two brackets, if there is a kind and a colon.
inline std::optional<Tag> tag_at(std::string_view text, std::size_t open, std::size_t close) {
    std::size_t colon = open + 1;
    while (text[colon] >= 'a' && text[colon] <= 'z') ++colon;
    if (colon == open + 1 || text[colon] != ':') return std::nullopt;
    return Tag{text.substr(open + 1, colon - open - 1), text.substr(colon + 1, close - colon - 1)};
}

}  // namespace detail

// The tags that are not inside another tag.
inline std::vector<Tag> read_tags(std::string_view text) {
    const std::vector<std::size_t> partner = detail::match_brackets(text);
    std::vector<Tag> tags;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '[' || partner[i] == detail::kNone) continue;
        if (const auto tag = detail::tag_at(text, i, partner[i])) {
            tags.push_back(*tag);
            i = partner[i];
        }
    }
    return tags;
}

// The bodies of all tags of this kind, no matter how deep they are.
inline std::vector<std::string_view> find_tags(std::string_view text, std::string_view kind) {
    const std::vector<std::size_t> partner = detail::match_brackets(text);
    std::vector<std::string_view> bodies;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '[' || partner[i] == detail::kNone) continue;
        const auto tag = detail::tag_at(text, i, partner[i]);
        if (tag && tag->kind == kind) bodies.push_back(tag->body);
    }
    return bodies;
}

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

    // Brackets without a partner
    const std::vector<Mistake>& mistakes() const { return mistakes_; }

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
        const std::vector<std::size_t> partner = detail::match_brackets(text_);
        std::size_t inside_until = 0;  // the end of the outermost open bracket
        std::size_t line_number = 0;

        for (std::size_t line = 0; line < text_.size();) {
            std::size_t next = text_.find('\n', line);
            next = next == std::string::npos ? text_.size() : next + 1;
            const bool separators_count = line >= inside_until;
            for (std::size_t i = line; i < next; ++i)
                if (text_[i] == '[' && partner[i] != detail::kNone)
                    inside_until = std::max(inside_until, partner[i]);
            ++line_number;
            for (std::size_t i = line; i < next; ++i)
                if ((text_[i] == '[' || text_[i] == ']') && partner[i] == detail::kNone)
                    mistakes_.push_back({line_number, i - line + 1, text_[i]});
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
    std::vector<Mistake> mistakes_;
};
