#include <cstddef>
#include <vector>

#include "block.h"
#include "free_list.h"
#include "test.h"

TEST(AllShortLists) {
    for (std::size_t n = 1; n <= 40; ++n) {
        std::vector<Block> blocks(n);
        for (std::size_t i = 0; i + 1 < n; ++i) blocks[i].next = &blocks[i + 1];
        CHECK(!has_circle(&blocks[0]));
        for (std::size_t back = 0; back < n; ++back) {
            blocks[n - 1].next = &blocks[back];
            CHECK(has_circle(&blocks[0]));
            CHECK(blocks[n - 1].next == &blocks[back]);
        }
    }
}

TEST(VeryLongList) {
    std::vector<Block> blocks(1'000'000);
    for (std::size_t i = 0; i + 1 < blocks.size(); ++i) blocks[i].next = &blocks[i + 1];
    CHECK(!has_circle(&blocks[0]));
    blocks.back().next = &blocks[999'990];
    CHECK(has_circle(&blocks[0]));
}
