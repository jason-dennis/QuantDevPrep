#include <cstddef>
#include <vector>

#include "block.h"
#include "free_list.h"
#include "test.h"

TEST(ReportsOfAllShortLists) {
    for (std::size_t n = 1; n <= 60; ++n) {
        std::vector<Block> blocks(n);
        for (std::size_t i = 0; i + 1 < n; ++i) blocks[i].next = &blocks[i + 1];
        CHECK_EQ(inspect(&blocks[0]).blocks, n);
        for (std::size_t back = 0; back < n; ++back) {
            blocks[n - 1].next = &blocks[back];
            const ListReport r = inspect(&blocks[0]);
            CHECK_EQ(r.blocks, n);
            CHECK_EQ(r.circle_length, n - back);
            CHECK(r.circle_start == &blocks[back]);
        }
    }
}

TEST(ReportOfAVeryLongList) {
    std::vector<Block> blocks(1'000'000);
    for (std::size_t i = 0; i + 1 < blocks.size(); ++i) blocks[i].next = &blocks[i + 1];
    blocks.back().next = &blocks[300'000];
    const ListReport r = inspect(&blocks[0]);
    CHECK_EQ(r.blocks, 1'000'000u);
    CHECK(r.circle_start == &blocks[300'000]);
}
