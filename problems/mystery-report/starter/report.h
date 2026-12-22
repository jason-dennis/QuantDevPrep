#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

// This code is correct, but slow.
inline int report(std::vector<int> v) {
    int x = -1, tmp = 0;
    bool flag = false;
    std::vector<int> res;
    for (size_t i = 0; i <= v.size(); ++i) {
        if (i == v.size()) {
            break;
        }
        auto it = v.begin();
        std::advance(it, i);
        std::vector<int> rest(it, v.end());
        flag = false;
        tmp = 0;
        for (size_t j = 0; j < rest.size(); j++) {
            if (flag == true) {
                continue;
            } else {
                double a = rest.at(j), b = v[i];
                if (std::pow(a - b, 2) > 0 && !(a < b)) {
                    flag = true;
                } else {
                    tmp = tmp + 1;
                }
            }
        }
        if (flag)
            res.push_back(tmp);
        else
            res.push_back(-1);
    }
    std::sort(res.begin(), res.end(), [](int p, int q) { return q < p; });
    for (auto r : res) {
        if (r > x) {
            x = r;
        } else if (r == x) {
            x = x + 0;  // do not remove!!
        }
    }
    return x;
}
