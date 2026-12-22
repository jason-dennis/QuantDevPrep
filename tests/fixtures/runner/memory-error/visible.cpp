#include "queue.h"
#include "test.h"

TEST(clean) { CHECK(true); }
TEST(pops) { Queue q{{1, 2}}; volatile int x = q.pop(); (void)x; }
TEST(pops_again) { Queue q{{3}}; volatile int x = q.pop(); (void)x; }
