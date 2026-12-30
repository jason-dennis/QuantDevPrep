#pragma once
#include <optional>
#include <string>
#include <vector>

struct Part {
    double factor;
    std::string cell;
};

class Sheet {
public:
    void set_value(const std::string& cell, double value) {
        (void)cell;
        (void)value;
    }

    // The cell is the sum of factor * value over all parts.
    void set_formula(const std::string& cell, const std::vector<Part>& parts) {
        (void)cell;
        (void)parts;
    }

    // Nothing if the cell has no value
    std::optional<double> get(const std::string& cell) const {
        (void)cell;
        return std::nullopt;
    }
};
