#include <algorithm>
#include <random>
#include <string>

#include "editor.h"
#include "test.h"

TEST(NothingToDo) {
    Editor e;
    CHECK_EQ(e.erase(5), 0u);
    e.type("");
    CHECK_EQ(e.move_to(3), 0u);
    CHECK_EQ(e.text(), std::string());
    e.type("ab");
    CHECK_EQ(e.erase(0), 0u);
    CHECK_EQ(e.cursor(), 2u);
}

TEST(CompareWithTwoHalves) {
    std::mt19937 random(5);
    Editor e;
    std::string before, after;
    for (int i = 0; i < 5'000; ++i) {
        const std::size_t n = random() % 6;
        if (random() % 3 == 0) {
            const std::size_t removed = std::min(n, before.size());
            CHECK_EQ(e.erase(n), removed);
            before.resize(before.size() - removed);
        } else if (random() % 3 == 0) {
            const std::string all = before + after;
            const std::size_t position = std::min<std::size_t>(random() % 60, all.size());
            CHECK_EQ(e.move_to(position), position);
            before = all.substr(0, position);
            after = all.substr(position);
        } else {
            const std::string text(n, static_cast<char>('a' + i % 26));
            e.type(text);
            before += text;
        }
        CHECK_EQ(e.text(), before + after);
        CHECK_EQ(e.cursor(), before.size());
    }
}
