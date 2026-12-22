#pragma once
#include <cstddef>
#include <vector>

// This code is correct, but slow.
// venues[i][j] is the probability to get exactly j lots at venue i.
inline double best_chance(int lots, int tries, std::vector<std::vector<double>> venues) {
    std::vector<double> results;
    if (lots == 0) return 1.0;
    if (lots < 0) return 0.0;
    if (tries == 0) return 0.0;
    for (int i = 0; i < (int)venues.size(); i++) {
        double sum = 0;
        std::vector<double> v = venues[i];
        for (int j = 0; j < (int)v.size(); j++) {
            if (v[j] > 0) {
                double x = best_chance(lots - j, tries - 1, venues);
                sum = sum + v[j] * x;
            }
        }
        results.push_back(sum);
    }
    double max = 0;
    for (int i = 0; i < (int)results.size(); i++)
        for (int k = 0; k < (int)results.size(); k++)
            if (results[i] > max && results[i] >= results[k]) max = results[i];
    return max;
}
