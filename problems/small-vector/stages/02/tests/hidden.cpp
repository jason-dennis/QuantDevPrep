#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "small_vector.h"
#include "test.h"

namespace {
struct Fragile {
    static inline int alive = 0;
    static inline int copies_left = 1000;
    int value;
    explicit Fragile(int v) : value(v) { ++alive; }
    Fragile(const Fragile& o) : value(o.value) {
        if (copies_left-- == 0) throw std::runtime_error("copy failed");
        ++alive;
    }
    Fragile& operator=(const Fragile&) = default;
    ~Fragile() { --alive; }
};
}  // namespace

TEST(AllCombinationsOfAssignment) {
    using V = SmallVector<std::shared_ptr<int>, 3>;
    const auto x = std::make_shared<int>(1);
    const auto y = std::make_shared<int>(2);
    for (const int to : {0, 2, 6}) {
        for (const int from : {0, 3, 9}) {
            V a, b, c;
            for (int i = 0; i < to; ++i) {
                a.push_back(x);
                c.push_back(x);
            }
            for (int i = 0; i < from; ++i) b.push_back(y);
            a = b;
            CHECK_EQ(a.size(), static_cast<std::size_t>(from));
            CHECK_EQ(y.use_count(), 1 + 2 * from);
            c = std::move(b);
            CHECK_EQ(c.size(), static_cast<std::size_t>(from));
            CHECK_EQ(b.size(), 0u);
            CHECK_EQ(y.use_count(), 1 + 2 * from);
            CHECK_EQ(x.use_count(), 1);
        }
    }
}

TEST(SelfAssignment) {
    SmallVector<std::string, 2> v;
    for (const char* s : {"a", "b", "c"}) v.push_back(s);
    auto& same = v;
    v = same;
    CHECK_EQ(v.size(), 3u);
    v = std::move(same);
    CHECK_EQ(v.size(), 3u);
    CHECK_EQ(v[2], "c");
}

TEST(FailedCopies) {
    {
        SmallVector<Fragile, 2> a, b;
        for (int i = 0; i < 5; ++i) a.push_back(Fragile(i));
        b.push_back(Fragile(42));
        const int before = Fragile::alive;
        for (const int allowed : {0, 1, 4}) {
            Fragile::copies_left = allowed;
            int thrown = 0;
            try {
                b = a;
            } catch (const std::runtime_error&) {
                ++thrown;
            }
            Fragile::copies_left = allowed;
            try {
                const SmallVector<Fragile, 2> c(a);
            } catch (const std::runtime_error&) {
                ++thrown;
            }
            CHECK_EQ(thrown, 2);
            CHECK_EQ(Fragile::alive, before);
            CHECK_EQ(b.size(), 1u);
            CHECK_EQ(b[0].value, 42);
        }
        Fragile::copies_left = 1000;
    }
    CHECK_EQ(Fragile::alive, 0);
}
