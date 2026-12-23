#include <stdexcept>
#include <string>

#include "editor.h"
#include "test.h"

TEST(GroupsInsideGroups) {
    Editor e;
    e.type("x");
    e.begin_group();
    e.type("a");
    e.begin_group();
    e.type("b");
    e.end_group();
    CHECK(!e.undo());
    e.type("c");
    e.end_group();
    e.type("d");
    CHECK_EQ(e.text(), std::string("xabcd"));
    e.undo();
    CHECK_EQ(e.text(), std::string("xabc"));
    e.undo();
    CHECK_EQ(e.text(), std::string("x"));
    e.undo();
    CHECK_EQ(e.text(), std::string());
    CHECK(e.redo() && e.redo() && e.redo() && !e.redo());
    CHECK_EQ(e.text(), std::string("xabcd"));
}

TEST(EmptyGroups) {
    Editor e;
    e.type("a");
    e.undo();
    e.begin_group();
    e.move_to(3);
    e.erase(1);
    CHECK(!e.redo());
    e.end_group();
    CHECK(e.redo());
    CHECK_EQ(e.text(), std::string("a"));
    e.begin_group();
    e.end_group();
    CHECK(e.undo());
    CHECK(!e.undo());
}

TEST(EndWithoutBegin) {
    Editor e;
    e.begin_group();
    e.end_group();
    bool thrown = false;
    try {
        e.end_group();
    } catch (const std::logic_error&) {
        thrown = true;
    }
    CHECK(thrown);
    e.type("a");
    CHECK(e.undo());
}

TEST(TypingAfterUndoIsANewStep) {
    Editor e;
    e.type("a");
    e.move_to(1);
    e.type("b");
    e.undo();
    e.type("c");
    e.type("d");
    CHECK_EQ(e.text(), std::string("acd"));
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("a"));
    CHECK(e.redo());
    e.type("e");
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("acd"));
}

TEST(TypingAfterAGroup) {
    Editor e;
    e.type("a");
    e.begin_group();
    e.end_group();
    e.type("b");
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("a"));
}

TEST(ManyKeys) {
    Editor e;
    for (int i = 0; i < 300'000; ++i) e.type("k");
    CHECK(e.undo());
    CHECK(e.text().empty());
    CHECK(!e.undo());
}
