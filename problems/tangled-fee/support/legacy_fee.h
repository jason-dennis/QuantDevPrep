#pragma once
#include <string>

struct Parcel {
    std::string country;
    long grams;  // at least 1
    long value;  // in cents, at least 0
    bool express = false;
    bool fragile = false;
    bool member = false;
};

// Do not change this function. Many invoices depend on it.
inline long legacy_fee(const Parcel& p) {
    long f = 0;
    if (p.country == "RO") {
        if (p.grams <= 2000) f = 1500;
        else f = 1500 + (p.grams - 2000 + 999) / 1000 * 200;
        if (p.express) f = f * 3 / 2;
    } else {
        if (p.country == "HU" || p.country == "BG") {
            f = 2500;
            if (p.grams > 2000) f += ((p.grams - 2000 + 999) / 1000) * 300;
        } else {
            f = 6000;
            if (p.grams > 500) f = f + (p.grams - 1) / 500 * 800;
        }
        if (p.express) f = f * 2;
    }
    if (p.value > 100000) {
        f += p.value / 200;
    } else {
        if (p.fragile) f += 700;
    }
    if (p.member) {
        if (!p.express) {
            f = f - f / 10;
            if (f < 1000) f = 1000;
        }
    }
    return f;
}
