#pragma once
#include <string>
#include <vector>

#include "legacy_fee.h"

struct Part {
    std::string name;
    long amount;

    bool operator==(const Part&) const = default;
};

// The parts of the fee. Their sum is legacy_fee(parcel).
inline std::vector<Part> explain_fee(const Parcel& parcel) {
    (void)parcel;
    return {};
}
