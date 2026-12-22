#include <cstdint>
#include <stdexcept>
#include <string>

#include "small_vector.h"
#include "test.h"

namespace {
struct NoDefault {
    static inline int created = 0;
    int value;
    explicit NoDefault(int v) : value(v) { ++created; }
    NoDefault(const NoDefault& o) : value(o.value) { ++created; }
};

struct alignas(64) Wide {
    int value;
};

struct Fragile {
    static inline int alive = 0;
    static inline int copies_left = 0;
    explicit Fragile(int) { ++alive; }
    Fragile(const Fragile&) {
        if (copies_left-- == 0) throw std::runtime_error("copy failed");
        ++alive;
    }
    ~Fragile() { --alive; }
};
}  // namespace

TEST(NothingIsCreatedInAdvance) {
    SmallVector<NoDefault, 8> v;
    CHECK_EQ(NoDefault::created, 0);
    v.push_back(NoDefault(3));
    CHECK_EQ(v[0].value, 3);
}

TEST(OwnElementAsArgument) {
    SmallVector<std::string, 1> v;
    v.push_back("a text that is long enough to live on the heap");
    for (int i = 0; i < 20; ++i) v.push_back(v[0]);
    for (const std::string& s : v) CHECK_EQ(s, "a text that is long enough to live on the heap");
}

TEST(LargeAlignment) {
    SmallVector<Wide, 2> v;
    for (int i = 0; i < 9; ++i) {
        v.push_back(Wide{i});
        for (const Wide& w : v) CHECK_EQ(reinterpret_cast<std::uintptr_t>(&w) % 64, 0u);
    }
    CHECK_EQ(v[8].value, 8);
}

TEST(FailedCopyWhileGrowingChangesNothing) {
    {
        SmallVector<Fragile, 2> v;
        const Fragile one(1);
        Fragile::copies_left = 100;
        v.push_back(one);
        v.push_back(one);
        for (const int allowed : {0, 1, 2}) {
            Fragile::copies_left = allowed;
            bool thrown = false;
            try {
                v.push_back(one);
            } catch (const std::runtime_error&) {
                thrown = true;
            }
            CHECK(thrown);
            CHECK_EQ(v.size(), 2u);
            CHECK(v.is_inline());
            CHECK_EQ(Fragile::alive, 3);
        }
    }
    CHECK_EQ(Fragile::alive, 0);
}
