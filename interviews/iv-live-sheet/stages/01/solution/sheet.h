#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct Part {
    double factor;
    std::string cell;
};

// Calculates only when somebody asks. The parts can come in any order.
class Sheet {
public:
    void set_value(const std::string& cell, double value) { cells_[cell] = {value, {}}; }

    void set_formula(const std::string& cell, const std::vector<Part>& parts) { cells_[cell] = {std::nullopt, parts}; }

    std::optional<double> get(const std::string& cell) const {
        std::unordered_map<std::string, std::optional<double>> known;  // each cell only once
        return calculate(cell, known);
    }

private:
    struct Cell {
        std::optional<double> value;
        std::vector<Part> parts;
    };

    std::optional<double> calculate(const std::string& name, std::unordered_map<std::string, std::optional<double>>& known) const {
        if (const auto found = known.find(name); found != known.end()) return found->second;
        std::optional<double> result;
        if (const auto found = cells_.find(name); found != cells_.end()) {
            result = found->second.value;
            if (!result) {
                result = 0;
                for (const Part& part : found->second.parts) {
                    const std::optional<double> value = calculate(part.cell, known);
                    if (!value) {
                        result.reset();
                        break;
                    }
                    *result += part.factor * *value;
                }
            }
        }
        return known[name] = result;
    }

    std::unordered_map<std::string, Cell> cells_;
};
