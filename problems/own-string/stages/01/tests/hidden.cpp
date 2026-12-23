#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "own_string.h"
#include "test.h"

TEST(APartOfItself) {
    String s = "abc";
    for (int i = 0; i < 4; ++i) s.append(s);
    CHECK_EQ(s.size(), 48u);
    CHECK_EQ(std::string_view(s).substr(45), std::string_view("abc"));
    s += std::string_view(s).substr(1, 2);
    CHECK_EQ(std::string_view(s).substr(45), std::string_view("abcbc"));
}

TEST(AnyCharacter) {
    using namespace std::string_view_literals;
    String s("a\0b"sv);
    CHECK_EQ(s.size(), 3u);
    s += "\0"sv;
    CHECK_EQ(s.size(), 4u);
    const String copy = s;
    CHECK(std::string_view(copy) == "a\0b\0"sv);
}

TEST(AssignedToItself) {
    String s = "a text that is long enough to be on the heap";
    String& same = s;
    s = same;
    CHECK_EQ(s.size(), 44u);
    s = std::move(same);
    s = "short";
    CHECK_EQ(std::string_view(s), std::string_view("short"));
}

TEST(CompareWithStdString) {
    std::mt19937 random(1);
    std::vector<String> mine(5);
    std::vector<std::string> expected(5);
    for (int i = 0; i < 20'000; ++i) {
        const std::size_t a = random() % 5, b = random() % 5;
        const std::string text(random() % 20, static_cast<char>('a' + i % 26));
        switch (random() % 6) {
            case 0: mine[a] = mine[b]; expected[a] = expected[b]; break;
            case 1:
                if (a == b) break;
                mine[a] = std::move(mine[b]);
                expected[a] = expected[b];
                expected[b].clear();
                CHECK(mine[b].empty());
                break;
            case 2: mine[a] = String(text); expected[a] = text; break;
            case 3: std::swap(mine[a], mine[b]); std::swap(expected[a], expected[b]); break;
            default:
                if (expected[a].size() < 300) {
                    mine[a] += text;
                    expected[a] += text;
                }
        }
        CHECK(std::string_view(mine[a]) == expected[a]);
        CHECK_EQ(mine[a].c_str()[expected[a].size()], '\0');
        CHECK(mine[a].capacity() >= mine[a].size());
    }
}

TEST(AppendIsFast) {
    String s;
    for (int i = 0; i < 1'000'000; ++i) s += "x";
    CHECK_EQ(s.size(), 1'000'000u);
}
