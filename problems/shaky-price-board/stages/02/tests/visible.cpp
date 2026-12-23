#include <string>

#include "price_board.h"
#include "test.h"

TEST(AListenerRemovesItself) {
    PriceBoard b;
    std::string log;
    int first = -1;
    first = b.subscribe([&, text = std::string(100, 'x')](const std::string& s, int p) {
        log += s + std::to_string(p) + " ";
        CHECK(b.unsubscribe(first));
        CHECK_EQ(text.size(), 100u);  // its own data is still there
    });
    CHECK_EQ(first, 0);
    CHECK_EQ(b.subscribe([&](const std::string&, int p) { log += "second" + std::to_string(p) + " "; }), 1);
    b.set("A", 1);
    b.set("A", 2);
    CHECK_EQ(log, std::string("A1 second1 second2 "));
    CHECK(!b.unsubscribe(first));
}
