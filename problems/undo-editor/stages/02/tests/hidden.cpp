#include <random>
#include <string>
#include <utility>
#include <vector>

#include "editor.h"
#include "test.h"

TEST(MovesAndEmptyCallsDoNotCount) {
    Editor e;
    e.type("abc");
    e.type("d");
    e.undo();
    e.move_to(0);
    e.erase(5);
    e.type("");
    CHECK(e.redo());
    CHECK_EQ(e.text(), std::string("abcd"));
    CHECK_EQ(e.cursor(), 4u);
}

TEST(CompareWithCompleteCopies) {
    std::mt19937 random(8);
    Editor e;
    struct State {
        std::string text;
        std::size_t cursor;
    };
    std::vector<std::pair<State, State>> done, undone;
    for (int i = 0; i < 8'000; ++i) {
        const State before{e.text(), e.cursor()};
        const auto choice = random() % 10;
        if (choice < 3) {
            CHECK_EQ(e.undo(), !done.empty());
            if (done.empty()) continue;
            CHECK_EQ(e.text(), done.back().first.text);
            CHECK_EQ(e.cursor(), done.back().first.cursor);
            undone.push_back(done.back());
            done.pop_back();
        } else if (choice < 5) {
            CHECK_EQ(e.redo(), !undone.empty());
            if (undone.empty()) continue;
            CHECK_EQ(e.text(), undone.back().second.text);
            CHECK_EQ(e.cursor(), undone.back().second.cursor);
            done.push_back(undone.back());
            undone.pop_back();
        } else if (choice < 6) {
            e.move_to(random() % 40);
        } else {
            if (choice < 9) e.type(std::string(1 + random() % 4, static_cast<char>('a' + i % 26)));
            else e.erase(random() % 5);
            if (e.text() == before.text) continue;
            done.push_back({before, {e.text(), e.cursor()}});
            undone.clear();
        }
    }
}
