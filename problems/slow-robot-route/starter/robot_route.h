#pragma once
#include <algorithm>
#include <climits>
#include <cstddef>
#include <string>
#include <vector>

// This code is correct, but slow.
inline bool is_lit(std::vector<std::string> map, int r, int c, bool off) {
    if (off) return false;
    for (int i = 0; i < (int)map.size(); i++)
        for (int j = 0; j < (int)map[i].size(); j++)
            if (map[i][j] == '1') {
                for (int k = i + 1; k < (int)map.size(); k++) { if (map[k][j] == '#') break; if (k == r && j == c) return true; }
                for (int k = i - 1; k >= 0; k--) { if (map[k][j] == '#') break; if (k == r && j == c) return true; }
                for (int k = j + 1; k < (int)map[i].size(); k++) { if (map[i][k] == '#') break; if (i == r && k == c) return true; }
                for (int k = j - 1; k >= 0; k--) { if (map[i][k] == '#') break; if (i == r && k == c) return true; }
            }
    return false;
}

inline int go(std::vector<std::string> map, int r, int c, bool off, int steps, std::vector<std::string> been) {
    if (r < 0 || c < 0 || r >= (int)map.size() || c >= (int)map[0].size()) return INT_MAX;
    if (map[r][c] == '#' || map[r][c] == '1') return INT_MAX;
    if (map[r][c] == 'E') return steps;
    if (is_lit(map, r, c, off)) return INT_MAX;
    if (map[r][c] == 'a') off = true;
    std::string key = std::to_string(r) + "," + std::to_string(c) + "," + (off ? "off" : "on");
    if (std::find(been.begin(), been.end(), key) != been.end()) return INT_MAX;
    been.push_back(key);
    int best = INT_MAX;
    best = std::min(best, go(map, r + 1, c, off, steps + 1, been));
    best = std::min(best, go(map, r - 1, c, off, steps + 1, been));
    best = std::min(best, go(map, r, c + 1, off, steps + 1, been));
    best = std::min(best, go(map, r, c - 1, off, steps + 1, been));
    return best;
}

inline int shortest_route(std::vector<std::string> map) {
    for (int i = 0; i < (int)map.size(); i++)
        for (int j = 0; j < (int)map[i].size(); j++)
            if (map[i][j] == 'S') {
                int x = go(map, i, j, false, 0, {});
                if (x == INT_MAX) return -1;
                else return x;
            }
    return -1;
}
