#include <string>
#include <vector>

#include "store.h"
#include "test.h"

TEST(LateChanges) {
    Store s;
    s.set("a", "3", 30);
    s.set("a", "1", 10);
    s.erase("a", 20);
    CHECK_EQ(s.get("a", 15).value(), std::string("1"));
    CHECK(!s.get("a", 25).has_value());
    CHECK_EQ(s.get("a", 30).value(), std::string("3"));
    s.set("a", "2", 20);
    CHECK_EQ(s.get("a", 25).value(), std::string("2"));
    CHECK_EQ(s.history("a").size(), 3u);
    s.erase("a", 20);
    CHECK(!s.history("a")[1].second.has_value());
    CHECK(s.history("b").empty());
}

TEST(Prefixes) {
    Store s;
    for (const char* k : {"b", "ab", "a", "abc", "ac", "aB"}) s.set(k, "1", 0);
    s.erase("abc", 5);
    CHECK_EQ(s.keys("ab", 4), (std::vector<std::string>{"ab", "abc"}));
    CHECK_EQ(s.keys("ab", 5), (std::vector<std::string>{"ab"}));
    CHECK_EQ(s.keys("", 0).size(), 6u);
    CHECK(s.keys("", -1).empty());
    CHECK(s.keys("abcd", 0).empty());
    CHECK_EQ(s.keys("b", 0), (std::vector<std::string>{"b"}));
}

TEST(ManyKeys) {
    Store s;
    for (int i = 0; i < 100'000; ++i) s.set("k" + std::to_string(i), "v", i);
    std::size_t sum = 0;
    for (int i = 0; i < 20'000; ++i) sum += s.keys("k9999", 100'000).size();
    CHECK_EQ(sum, 20'000u * 11u);
}
