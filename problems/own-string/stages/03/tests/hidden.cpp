#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "own_string.h"
#include "test.h"

TEST(LongChains) {
    String s;
    for (int i = 0; i < 300'000; ++i) s = std::move(s) + "ab";
    CHECK_EQ(s.size(), 600'000u);
    CHECK((std::is_same_v<decltype(String() + "x"), String>));
}

TEST(TheResultIsAValue) {
    const auto& kept = String("a text that is long enough") + " to be on the heap";
    CHECK(kept == "a text that is long enough to be on the heap");
}

TEST(AllComparisons) {
    const char* texts[] = {"", "a", "ab", "b", "B", "a long text that is on the heap", "a long text that is on the heaq"};
    for (const std::string_view a : texts)
        for (const std::string_view b : texts) {
            const String x(a), y(b);
            CHECK_EQ(x == y, a == b);
            CHECK_EQ(x != y, a != b);
            CHECK_EQ(x < y, a < b);
            CHECK_EQ(x >= y, a >= b);
            CHECK_EQ(x > b, a > b);
            CHECK_EQ(a <= y, a <= b);
            CHECK_EQ(a.data() == y, a == b);
            CHECK_EQ(x != b.data(), a != b);
        }
}

TEST(ReserveAndConcat) {
    String s = "abc";
    s.reserve(100);
    CHECK(s.capacity() >= 100);
    CHECK(s == "abc");
    CHECK_EQ(s.c_str()[3], '\0');
    const std::size_t capacity = s.capacity();
    s.reserve(5);
    CHECK_EQ(s.capacity(), capacity);
    CHECK(String::concat({}) == "");
    s = String::concat({s, std::string_view(s).substr(1), "", s});
    CHECK(s == "abcbcabc");
    s = s + s;
    CHECK(s == "abcbcabcabcbcabc");
    s = std::move(s) + s;
    CHECK_EQ(s.size(), 32u);
}
