#pragma once
#include <array>

inline constexpr int kVenues = 5;

// One number of shares for each venue
using Shares = std::array<int, kVenues>;

// What every share costs at each venue, in units of 1/100 cent. Negative: you get money.
inline constexpr std::array<double, kVenues> kFees = {30, 22, 10, 4, -8};

// A share that was not bought is bought a moment later at a worse price.
inline constexpr double kMissedShare = 100;

// The cost of one message to a venue, no matter how many shares it has
inline constexpr double kMessage = 1'000;
