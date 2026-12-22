#include <vector>

#include "block.h"
#include "free_list.h"
#include "test.h"

TEST(NothingToRepair) {
    std::vector<Block> pool(3);
    pool[2].next = &pool[0];
    Block* head = &pool[2];
    const Repair r = repair(head, pool);
    CHECK(r.damage == Damage::None);
    CHECK_EQ(r.kept, 2u);
    CHECK(head == &pool[2] && pool[2].next == &pool[0]);
}

TEST(CutTheCircle) {
    std::vector<Block> pool(5);
    pool[0].next = &pool[3];
    pool[3].next = &pool[1];
    pool[1].next = &pool[3];
    Block* head = &pool[0];
    const Repair r = repair(head, pool);
    CHECK(r.damage == Damage::Circle);
    CHECK_EQ(r.kept, 3u);
    CHECK(pool[1].next == nullptr);
    CHECK(pool[3].next == &pool[1]);
}

TEST(CutBeforeABadLink) {
    std::vector<Block> pool(3);
    Block outside;
    pool[0].next = &pool[1];
    pool[1].next = &outside;
    Block* head = &pool[0];
    const Repair r = repair(head, pool);
    CHECK(r.damage == Damage::BadLink);
    CHECK_EQ(r.kept, 2u);
    CHECK(pool[1].next == nullptr);
}
