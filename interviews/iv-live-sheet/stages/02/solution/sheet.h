#pragma once
#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

struct Part {
    double factor;
    std::string cell;
};

// Every cell knows its value and who depends on it. After a change, everything that
// depends on it is calculated once, in an order in which all parts are ready.
class Sheet {
public:
    using Listener = std::function<void(const std::string&, std::optional<double>)>;

    explicit Sheet(Listener listener = {}) : listener_(std::move(listener)) {}

    void set_value(const std::string& cell, double value) {
        disconnect(cell);
        cells_[cell].input = value;
        changed({cell});
    }

    bool set_formula(const std::string& cell, const std::vector<Part>& parts) {
        // It would depend on itself if one of its parts already depends on it.
        const std::vector<std::string> after = order({cell});
        const std::unordered_set<std::string> later(after.begin(), after.end());
        for (const Part& part : parts)
            if (later.contains(part.cell)) return false;
        disconnect(cell);
        Cell& c = cells_[cell];
        c.input.reset();
        c.parts = parts;
        for (const Part& part : parts) cells_[part.cell].users.insert(cell);
        changed({cell});
        return true;
    }

    std::optional<double> get(const std::string& cell) const {
        const auto found = cells_.find(cell);
        return found == cells_.end() ? std::nullopt : found->second.value;
    }

private:
    struct Cell {
        std::optional<double> input;  // only without a formula
        std::vector<Part> parts;
        std::unordered_set<std::string> users;
        std::optional<double> value;
    };

    void disconnect(const std::string& cell) {
        for (const Part& part : cells_[cell].parts) cells_[part.cell].users.erase(cell);
        cells_[cell].parts.clear();
    }

    // These cells and everything that depends on them. Each cell comes after its parts.
    std::vector<std::string> order(const std::vector<std::string>& starts) const {
        std::vector<std::string> result;
        std::unordered_set<std::string> seen;
        const std::function<void(const std::string&)> visit = [&](const std::string& name) {
            if (!seen.insert(name).second) return;
            if (const auto found = cells_.find(name); found != cells_.end())
                for (const std::string& user : found->second.users) visit(user);
            result.push_back(name);
        };
        for (const std::string& start : starts) visit(start);
        std::reverse(result.begin(), result.end());
        return result;
    }

    void changed(const std::vector<std::string>& starts) {
        std::vector<std::string> news;
        for (const std::string& name : order(starts)) {
            Cell& cell = cells_[name];
            const std::optional<double> value = calculate(cell);
            if (value == cell.value) continue;
            cell.value = value;
            news.push_back(name);
        }
        if (!listener_) return;
        for (const std::string& name : news) listener_(name, cells_[name].value);
    }

    std::optional<double> calculate(const Cell& cell) const {
        if (cell.input || cell.parts.empty()) return cell.input;
        double sum = 0;
        for (const Part& part : cell.parts) {
            const std::optional<double>& value = cells_.at(part.cell).value;
            if (!value) return std::nullopt;
            sum += part.factor * *value;
        }
        return sum;
    }

    Listener listener_;
    std::unordered_map<std::string, Cell> cells_;
};
