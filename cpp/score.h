// Small tools for the markets of scored C++ challenges.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace qdp {

// What one simulated day returns.
struct DayResult {
    double result = 0;                                    // the larger, the better
    std::vector<std::pair<std::string, double>> details;  // shown in a table
    std::vector<double> chart;                            // for example the wealth over the day
};

// Random numbers that are the same with every compiler and standard library.
class Random {
public:
    explicit Random(std::uint64_t seed) : state_(seed) {}

    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    // From 0 to 1, without 1
    double uniform() { return static_cast<double>(next() >> 11) * 0x1.0p-53; }
    bool chance(double probability) { return uniform() < probability; }
    // Both borders are included.
    int between(int low, int high) {
        return low + static_cast<int>(next() % static_cast<std::uint64_t>(high - low + 1));
    }
    double normal() {
        // Two variables, because C++ does not fix the order of two calls in one expression.
        // With another order, another compiler would create other days.
        const double first = uniform();
        const double second = uniform();
        return std::sqrt(-2 * std::log(1 - first)) * std::cos(6.283185307179586 * second);
    }
    double exponential(double mean) { return -mean * std::log(1 - uniform()); }

private:
    std::uint64_t state_;
};

// Follows the wealth over the day: the final profit and the largest loss from a peak.
class Wealth {
public:
    explicit Wealth(std::size_t steps, std::size_t points = 200) : every_(std::max<std::size_t>(1, steps / points)) {}

    void add(double wealth) {
        last_ = wealth;
        peak_ = std::max(peak_, wealth);
        drawdown_ = std::max(drawdown_, peak_ - wealth);
        if (count_++ % every_ == 0) chart_.push_back(wealth);
    }

    double profit() const { return last_; }
    double drawdown() const { return drawdown_; }
    const std::vector<double>& chart() const { return chart_; }

private:
    std::size_t every_;
    std::size_t count_ = 0;
    double last_ = 0;
    double peak_ = 0;
    double drawdown_ = 0;
    std::vector<double> chart_;
};

}  // namespace qdp

// Every challenge has this function in market/run_day.cpp. It uses a new Strategy for each day.
qdp::DayResult run_day(std::uint64_t seed);
