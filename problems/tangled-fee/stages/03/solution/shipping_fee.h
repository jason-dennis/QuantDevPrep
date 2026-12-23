#pragma once
#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "legacy_fee.h"

struct Part {
    std::string name;
    long amount;

    bool operator==(const Part&) const = default;
};

struct Zone {
    long base;             // in cents
    long free_grams;       // included in the base price
    long step_grams;       // each started step costs step_price
    long step_price;
    long express_percent;  // added for express
};

namespace detail {

// Each step gets the parcel and the fee so far, and returns what it adds.
inline long weight(const Parcel& p, const Zone& zone) {
    const long extra = p.grams - zone.free_grams;
    return extra <= 0 ? 0 : (extra + zone.step_grams - 1) / zone.step_grams * zone.step_price;
}

inline long express(const Parcel& p, const Zone& zone, long fee) {
    return p.express ? fee * zone.express_percent / 100 : 0;
}

inline bool is_insured(const Parcel& p) { return p.value > 100'000; }

inline long insurance(const Parcel& p) { return is_insured(p) ? p.value / 200 : 0; }

inline long fragile(const Parcel& p) { return p.fragile && !is_insured(p) ? 700 : 0; }

inline long member(const Parcel& p, long fee) { return p.member && !p.express ? -(fee / 10) : 0; }

}  // namespace detail

// Gets the parcel, its zone and the fee so far, and returns what it adds.
using Step = std::function<long(const Parcel&, const Zone&, long)>;

class FeeCalculator {
public:
    explicit FeeCalculator(Zone other_countries) : other_(other_countries) {
        add_step("base", [](const Parcel&, const Zone& zone, long) { return zone.base; });
        add_step("weight", [](const Parcel& p, const Zone& zone, long) { return detail::weight(p, zone); });
        add_step("express", &detail::express);
        add_step("insurance", [](const Parcel& p, const Zone&, long) { return detail::insurance(p); });
        add_step("fragile", [](const Parcel& p, const Zone&, long) { return detail::fragile(p); });
        add_step("member", [](const Parcel& p, const Zone&, long fee) { return detail::member(p, fee); });
    }

    void set_zone(const std::string& country, Zone zone) { zones_[country] = zone; }

    // Adds a step at the end, or before the step with the name `before`.
    void add_step(const std::string& name, Step step, const std::string& before = "") {
        if (name.empty() || find(name) != steps_.end())
            throw std::invalid_argument("FeeCalculator: this name cannot be used: " + name);
        const auto position = before.empty() ? steps_.end() : find(before);
        if (!before.empty() && position == steps_.end())
            throw std::invalid_argument("FeeCalculator: there is no step " + before);
        steps_.insert(position, {name, std::move(step)});
    }

    bool remove_step(const std::string& name) {
        const auto position = find(name);
        if (position == steps_.end()) return false;
        steps_.erase(position);
        return true;
    }

    std::vector<Part> explain(const Parcel& parcel) const {
        std::vector<Part> parts;
        run(parcel, [&](const std::string& name, long amount) { parts.push_back({name, amount}); });
        return parts;
    }

    long fee(const Parcel& parcel) const {
        return run(parcel, [](const std::string&, long) {});
    }

private:
    struct NamedStep {
        std::string name;
        Step step;
    };

    std::vector<NamedStep>::iterator find(const std::string& name) {
        return std::ranges::find(steps_, name, &NamedStep::name);
    }

    // Tells on_part about every part that is not 0. Returns the fee.
    template <class OnPart>
    long run(const Parcel& parcel, OnPart on_part) const {
        const auto found = zones_.find(parcel.country);
        const Zone& zone = found == zones_.end() ? other_ : found->second;
        long fee = 0;
        for (const auto& [name, step] : steps_) {
            const long amount = step(parcel, zone, fee);
            if (amount == 0) continue;
            fee += amount;
            on_part(name, amount);
        }
        return fee;
    }

    Zone other_;
    std::unordered_map<std::string, Zone> zones_;
    std::vector<NamedStep> steps_;
};

inline FeeCalculator legacy_calculator() {
    FeeCalculator calculator({6000, 500, 500, 800, 100});
    calculator.set_zone("RO", {1500, 2000, 1000, 200, 50});
    calculator.set_zone("HU", {2500, 2000, 1000, 300, 100});
    calculator.set_zone("BG", {2500, 2000, 1000, 300, 100});
    return calculator;
}
