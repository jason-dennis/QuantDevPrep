#include <vector>

#include "monitor.h"
#include "test.h"

TEST(TheLongestSilenceIsFirst) {
    Monitor m(10);
    for (const int c : {5, 3, 9, 1}) m.heard(c, 0);
    m.heard(3, 1);
    m.heard(5, 1);
    CHECK_EQ(m.expired(100), (std::vector<int>{9, 1, 3, 5}));
}

TEST(BackAgain) {
    Monitor m(10);
    m.heard(1, 0);
    CHECK_EQ(m.expired(11), (std::vector<int>{1}));
    m.heard(1, 12);
    CHECK(m.expired(22).empty());
    CHECK_EQ(m.expired(23), (std::vector<int>{1}));
}

TEST(ManyClientsManyQuestions) {
    Monitor m(1'000'000);
    for (int c = 0; c < 50'000; ++c) m.heard(c, c);
    std::size_t found = 0;
    for (int i = 0; i < 200'000; ++i) found += m.expired(50'000 + i).size();
    CHECK_EQ(found, 0u);
    CHECK_EQ(m.expired(1'000'003), (std::vector<int>{0, 1, 2}));
}
