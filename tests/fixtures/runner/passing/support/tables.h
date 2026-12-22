#pragma once
#include <vector>
#include "test.h"

inline std::vector<qdp::Row> sum_rows(const std::vector<int>& sums) {
    std::vector<qdp::Row> rows;
    for (int s : sums) rows.push_back({"add", qdp::to_text(s)});
    return rows;
}
#define CHECK_SUMS(actual, ...)                                  \
    qdp::check_table(QDP_HERE(actual), {"call", "result"},       \
                     sum_rows(actual), sum_rows(std::vector<int> __VA_ARGS__))
