#pragma once
#include <string>
#include <vector>

#include "legacy_fee.h"

struct Part {
    std::string name;
    long amount;

    bool operator==(const Part&) const = default;
};

namespace detail {

struct Zone {
    long base;
    long free_grams;
    long step_grams;
    long step_price;
    long express_percent;
};

inline Zone zone_of(const std::string& country) {
    if (country == "RO") return {1500, 2000, 1000, 200, 50};
    if (country == "HU" || country == "BG") return {2500, 2000, 1000, 300, 100};
    return {6000, 500, 500, 800, 100};
}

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

// The parts of the fee. Their sum is legacy_fee(parcel).
inline std::vector<Part> explain_fee(const Parcel& parcel) {
    const detail::Zone zone = detail::zone_of(parcel.country);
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
