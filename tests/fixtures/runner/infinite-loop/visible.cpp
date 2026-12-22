#include "test.h"

volatile bool keep_going = true;
TEST(before) { CHECK(true); }
TEST(never_ends) { while (keep_going) {} }
TEST(after) { CHECK(true); }
