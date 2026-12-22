#include <memory>
#include <random>
#include <utility>
#include <vector>

#include "slot_map.h"
#include "test.h"

TEST(MoveOnlyTypes) {
    SlotMap<std::unique_ptr<int>> m;
    const Handle a = m.insert(std::make_unique<int>(1));
    const Handle b = m.insert(std::make_unique<int>(2));
    CHECK(m.erase(a));
    CHECK_EQ(**m.get(b), 2);
    CHECK(m.erase(b));
    CHECK_EQ(m.size(), 0u);
}

TEST(ErasedObjectsAreDestroyed) {
    const auto shared = std::make_shared<int>(1);
    SlotMap<std::shared_ptr<int>> m;
    std::vector<Handle> handles;
    for (int i = 0; i < 5; ++i) handles.push_back(m.insert(shared));
    CHECK_EQ(shared.use_count(), 6);
    m.erase(handles[1]);
    m.erase(handles[4]);
    CHECK_EQ(shared.use_count(), 4);
}

TEST(RandomInsertAndErase) {
    std::mt19937 rng(6);
    SlotMap<int> m;
    std::vector<std::pair<Handle, int>> live;
    std::vector<Handle> dead;
    for (int i = 0; i < 20'000; ++i) {
        if (live.empty() || rng() % 5 < 3) {
            live.emplace_back(m.insert(i), i);
        } else {
            const std::size_t k = rng() % live.size();
            CHECK(m.erase(live[k].first));
            dead.push_back(live[k].first);
            live[k] = live.back();
            live.pop_back();
        }
        CHECK_EQ(m.size(), live.size());
        if (!live.empty()) {
            const auto& [h, value] = live[rng() % live.size()];
            CHECK(m.get(h) != nullptr);
            CHECK_EQ(*m.get(h), value);
        }
        if (!dead.empty()) CHECK(m.get(dead[rng() % dead.size()]) == nullptr);
    }
}
