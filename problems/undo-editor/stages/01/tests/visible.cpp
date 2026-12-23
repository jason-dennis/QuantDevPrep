#include <string>

#include "editor.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    Editor e;
    e.type("hello world");
    CHECK_EQ(e.move_to(5), 5u);
    e.type(",");
    CHECK_EQ(e.text(), std::string("hello, world"));
    CHECK_EQ(e.erase(3), 3u);
    CHECK_EQ(e.text(), std::string("hel world"));
    CHECK_EQ(e.cursor(), 3u);
    CHECK_EQ(e.move_to(99), 9u);
    e.move_to(2);
    CHECK_EQ(e.erase(10), 2u);
    CHECK_EQ(e.text(), std::string("l world"));
    CHECK_EQ(e.cursor(), 0u);
}
