#include "add.h"
#include "tables.h"
#include "test.h"

TEST(adds_two_numbers) { CHECK_EQ(add(2, 3), 5); }
TEST(adds_in_a_table) {
    const std::vector<int> sums{add(1, 1), add(1, 2)};
    CHECK_SUMS(sums, {2, 3});
}
