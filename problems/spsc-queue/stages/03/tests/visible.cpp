#include <array>
#include <cstdint>

#include "spsc_queue.h"
#include "test.h"

struct Packet {
    std::uint64_t sequence = 0;
    std::array<char, 2048> data{};
};

TEST(BuildInTheQueue) {
    SpscQueue<Packet> q(2);
    CHECK(q.front() == nullptr);
    Packet* p = q.claim();
    CHECK(p != nullptr);
    p->sequence = 7;
    CHECK(q.front() == nullptr);
    CHECK(q.claim() == p);
    q.publish();
    CHECK(q.front() == p);
    CHECK_EQ(q.front()->sequence, 7u);
    q.pop();
    CHECK(q.front() == nullptr);
}

TEST(ClaimWhenFull) {
    SpscQueue<int> q(1);
    *q.claim() = 1;
    q.publish();
    CHECK(q.claim() == nullptr);
    CHECK_EQ(q.try_pop(), 1);
    CHECK(q.claim() != nullptr);
}
