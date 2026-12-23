#pragma once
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

class FeeCalculator {
public:
    explicit FeeCalculator(Zone other_countries) : other_(other_countries) {}

    void set_zone(const std::string& country, Zone zone) { zones_[country] = zone; }

    std::vector<Part> explain(const Parcel& parcel) const {
        const auto found = zones_.find(parcel.country);
        const Zone& zone = found == zones_.end() ? other_ : found->second;
        std::vector<Part> parts;
        long fee = 0;
        const auto add = [&](const char* name, long amount) {
            if (amount == 0) return;
            parts.push_back({name, amount});
            fee += amount;
        };
        add("base", zone.base);
        add("weight", detail::weight(parcel, zone));
        add("express", detail::express(parcel, zone, fee));
        add("insurance", detail::insurance(parcel));
        add("fragile", detail::fragile(parcel));
        add("member", detail::member(parcel, fee));
        return parts;
    }

    long fee(const Parcel& parcel) const {
        long sum = 0;
        for (const Part& part : explain(parcel)) sum += part.amount;
        return sum;
    }

private:
    Zone other_;
    std::unordered_map<std::string, Zone> zones_;
};

inline FeeCalculator legacy_calculator() {
    FeeCalculator calculator({6000, 500, 500, 800, 100});
    calculator.set_zone("RO", {1500, 2000, 1000, 200, 50});
    calculator.set_zone("HU", {2500, 2000, 1000, 300, 100});
    calculator.set_zone("BG", {2500, 2000, 1000, 300, 100});
    return calculator;
}
