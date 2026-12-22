#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

class Sheet {
public:
    // text: the whole page
    explicit Sheet(std::string text) { (void)text; }

    // The number of rows without the title row
    std::size_t row_count() const { return 0; }

    // The index of the column with this title, starting with 0
    std::optional<std::size_t> column(std::string_view title) const {
        (void)title;
        return std::nullopt;
    }

    // The text of one cell. Both numbers start with 0.
    std::string_view cell(std::size_t row, std::size_t column) const {
        (void)row;
        (void)column;
        return {};
    }
};
