#include <stdexcept>
#include <string>

#include "editor.h"
#include "test.h"

TEST(TypingAndGroups) {
    Editor e;
    e.type("h");
    e.type("i");
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string());
    CHECK(e.redo());
    CHECK_EQ(e.text(), std::string("hi"));

    e.begin_group();
    e.move_to(0);
    e.type("oh ");
    e.move_to(5);
    e.type("!");
    CHECK(!e.undo());
    e.end_group();
    CHECK_EQ(e.text(), std::string("oh hi!"));
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("hi"));
    CHECK_EQ(e.cursor(), 0u);
    CHECK(e.redo());
    CHECK_EQ(e.text(), std::string("oh hi!"));
    CHECK_EQ(e.cursor(), 6u);
}

TEST(WhatEndsTheTyping) {
    Editor e;
    e.type("a");
    e.move_to(1);
    e.type("b");
    e.erase(0);
    e.type("");
    e.type("c");
    e.erase(1);
    e.type("d");
    CHECK_EQ(e.text(), std::string("abd"));
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("ab"));
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("abc"));
    CHECK(e.undo());
    CHECK_EQ(e.text(), std::string("a"));
    CHECK(e.undo());
    CHECK(!e.undo());
}
