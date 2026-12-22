#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using Seconds = std::int64_t;

class TaxiRank {
public:
    // The number of places in every lane, starting with the front lane
    explicit TaxiRank(std::vector<std::size_t> places) { (void)places; }

    // A taxi arrives. shift_end: the time when its driver goes home
    bool arrive(Seconds now, const std::string& plate, Seconds shift_end) {
        (void)now;
        (void)plate;
        (void)shift_end;
        return false;
    }

    // The next taxi leaves. Returns its plate.
    std::optional<std::string> depart(Seconds now) {
        (void)now;
        return std::nullopt;
    }

    // The plates in every lane, starting with the front lane
    std::vector<std::vector<std::string>> lanes(Seconds now) {
        (void)now;
        return {};
    }
};
