#include <vector>

#include "report.h"
#include "test.h"

TEST(WaitsOfTheExample) {
    CHECK_EQ(waits({5, 1, 2, 9, 4}), (std::vector<int>{3, 1, 1, -1, -1}));
    CHECK_EQ(waits({}), (std::vector<int>{}));
    CHECK_EQ(report({5, 1, 2, 9, 4}), 3);
}
