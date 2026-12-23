#include <string>
#include <vector>

#include "price_board.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    PriceBoard b;
    b.set("AAA", 100);
    b.set("BBB", 300);
    b.set("CCC", 300);
    CHECK_EQ(b.size(), 3u);
    CHECK_EQ(b.most_expensive(), std::string("BBB"));
    CHECK_EQ(b.average(), 233);
    CHECK(b.newest(2) == (std::vector<std::string>{"CCC", "BBB"}));
    CHECK(b.remove("AAA"));
    CHECK_EQ(b.price("CCC"), 300);
    CHECK_EQ(b.price("AAA"), 0);
}
