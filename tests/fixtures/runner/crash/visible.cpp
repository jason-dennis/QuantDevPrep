#include <cstdlib>
#include "test.h"

int* volatile null_pointer = nullptr;
TEST(before) { CHECK(true); }
TEST(null_pointer_write) { *null_pointer = 1; }
TEST(aborts) { std::abort(); }
TEST(after) { CHECK(true); }
