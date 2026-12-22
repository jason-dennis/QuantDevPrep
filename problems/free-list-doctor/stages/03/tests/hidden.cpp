#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "block.h"
#include "free_list.h"
#include "test.h"

TEST(EmptyListAndEmptyPool) {
    Block* head = nullptr;
    CHECK(repair(head, {}).damage == Damage::None);
    Block outside;
    head = &outside;
    CHECK(repair(head, {}).damage == Damage::BadLink);
    CHECK(head == nullptr);
}

TEST(BadAddresses) {
    std::vector<Block> pool(4);
    const auto begin = reinterpret_cast<std::uintptr_t>(pool.data());
    const std::uintptr_t bad[] = {1, begin + 8, begin - sizeof(Block), begin + 4 * sizeof(Block),
                                  begin + 2 * sizeof(Block) + 1, ~std::uintptr_t{0} - 7};
    for (const std::uintptr_t address : bad) {
        Block* head = &pool[2];
        pool[2].next = reinterpret_cast<Block*>(address);
        Repair r = repair(head, pool);
        CHECK(r.damage == Damage::BadLink);
        CHECK_EQ(r.kept, 1u);
        CHECK(pool[2].next == nullptr);
        head = reinterpret_cast<Block*>(address);
        r = repair(head, pool);
        CHECK(r.damage == Damage::BadLink);
        CHECK_EQ(r.kept, 0u);
        CHECK(head == nullptr);
    }
}

TEST(AllCircles) {
    for (std::size_t n = 1; n <= 30; ++n)
        for (std::size_t back = 0; back < n; ++back) {
            std::vector<Block> pool(n + back % 3);
            for (std::size_t i = 0; i + 1 < n; ++i) pool[i].next = &pool[i + 1];
            pool[n - 1].next = &pool[back];
            Block* head = &pool[0];
            const Repair r = repair(head, pool);
            CHECK(r.damage == Damage::Circle);
            CHECK_EQ(r.kept, n);
            for (std::size_t i = 0; i < n; ++i)
                CHECK(pool[i].next == (i + 1 < n ? &pool[i + 1] : nullptr));
        }
}

TEST(AllBlocksAreFree) {
    std::vector<Block> pool(500'000);
    for (std::size_t i = 0; i + 1 < pool.size(); ++i) pool[i].next = &pool[i + 1];
    Block* head = &pool[0];
    const Repair r = repair(head, pool);
    CHECK(r.damage == Damage::None);
    CHECK_EQ(r.kept, pool.size());
}

TEST(OnlyPartOfTheMemoryIsThePool) {
    std::vector<Block> memory(6);
    const std::span<Block> pool = std::span(memory).subspan(1, 3);
    memory[1].next = &memory[3];
    memory[3].next = &memory[4];
    Block* head = &memory[1];
    const Repair r = repair(head, pool);
    CHECK(r.damage == Damage::BadLink);
    CHECK_EQ(r.kept, 2u);
}
