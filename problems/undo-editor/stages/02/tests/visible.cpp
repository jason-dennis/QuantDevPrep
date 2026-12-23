#include <string>

#include "editor.h"
#include "test.h"

TEST(UndoTheExample) {
    Editor e;
    e.type("ab");
    e.type("cd");
    e.move_to(1);
    e.erase(1);
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("abcd"));
    CHECK_EQ(e.cursor(), 1u);
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("ab"));
    CHECK_EQ(e.cursor(), 2u);
    CHECK(e.redo());
    CHECK_EQ(e.cursor(), 4u);
    e.type("x");
    CHECK(!e.redo());
    CHECK_EQ(e.text(), std::string("abcdx"));
}

TEST(NothingToUndo) {
    Editor e;
    CHECK(!e.undo());
    CHECK(!e.redo());
    e.type("");
    e.erase(3);
    CHECK(!e.undo());
}

TEST(LongTextAndManyChanges) {
    Editor e;
    const std::string start(1'000'000, 'x');
    e.type(start);
    for (int i = 0; i < 10'000; ++i) {
        e.type("ab");
        e.erase(1);
    }
    for (int i = 0; i < 20'000; ++i) CHECK(e.undo());
    CHECK(e.text() == start);
}
