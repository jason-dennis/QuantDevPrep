#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "own_string.h"
#include "test.h"

TEST(EveryLength) {
    for (std::size_t a = 0; a < 35; ++a)
        for (std::size_t b = 0; b < 35; ++b) {
            const std::string x(a, 'x'), y(b, 'y');
            String s = std::string_view(x);
            s += std::string_view(y);
            CHECK(std::string_view(s) == x + y);
            String t = std::string_view(y);
            t = s;
            CHECK(std::string_view(t) == x + y);
            t = String(std::string_view(x));
            t = std::move(s);
            CHECK(std::string_view(t) == x + y);
            CHECK_EQ(t.c_str()[a + b], '\0');
            CHECK_EQ(s.c_str()[0], '\0');
        }
}

TEST(NoAddressIntoAnotherObject) {
    std::vector<String> names;
    for (int i = 0; i < 200; ++i) names.push_back(String(std::to_string(i)));  // The vector moves them again and again.
    for (std::size_t i = 0; i < 200; ++i) CHECK(std::string_view(names[i]) == std::to_string(i));
    std::swap(names[3], names[150]);
    CHECK(std::string_view(names[3]) == "150");
}

TEST(CompareWithStdString) {
    std::mt19937 random(2);
    std::vector<String> mine(5);
    std::vector<std::string> expected(5);
    for (int i = 0; i < 30'000; ++i) {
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
            case 3: mine[a].append(mine[a]); expected[a] += expected[a]; break;
            default: mine[a] += text; expected[a] += text;
        }
        if (expected[a].size() > 100) {
            mine[a] = "";
            expected[a] = "";
        }
        CHECK(std::string_view(mine[a]) == expected[a]);
        CHECK_EQ(mine[a].c_str()[mine[a].size()], '\0');
    }
}
