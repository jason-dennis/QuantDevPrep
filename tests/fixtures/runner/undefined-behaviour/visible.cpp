#include "add.h"
#include "test.h"

volatile int big = 2147483647;
TEST(overflows) { volatile int sum = add(big, 1); (void)sum; }
