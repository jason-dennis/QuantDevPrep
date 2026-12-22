#include <string>

#include "small_vector.h"
#include "test.h"

static std::string text(const SmallVector<std::string, 3>& v) {
    std::string all;
    for (const std::string& s : v) all += s;
    return all;
}

TEST(InsertAndErase) {
    SmallVector<std::string, 3> v;
    v.insert(0, "c");
    v.insert(0, "a");
    v.insert(1, "b");
    CHECK_EQ(text(v), "abc");
    v.insert(3, "d");
    CHECK_EQ(text(v), "abcd");
    v.erase(1);
    CHECK_EQ(text(v), "acd");
    v.erase(2);
    v.erase(0);
    CHECK_EQ(text(v), "c");
}

TEST(OwnElement) {
    SmallVector<std::string, 3> v;
    for (const char* s : {"a", "b", "c"}) v.push_back(s);
    v.insert(0, v[2]);
    CHECK_EQ(text(v), "cabc");
}

TEST(ShrinkMovesBackInside) {
    SmallVector<std::string, 3> v;
    v.reserve(50);
    CHECK_EQ(v.capacity(), 50u);
    CHECK(!v.is_inline());
    for (const char* s : {"a", "b", "c", "d"}) v.push_back(s);
    v.shrink_to_fit();
    CHECK_EQ(v.capacity(), 4u);
    v.pop_back();
    v.shrink_to_fit();
    CHECK(v.is_inline());
    CHECK_EQ(v.capacity(), 3u);
    CHECK_EQ(text(v), "abc");
}
