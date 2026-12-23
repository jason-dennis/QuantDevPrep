#include <stdexcept>
#include <string>
#include <vector>

#include "price_board.h"
#include "test.h"

TEST(RemoveOthersAndAddNewOnes) {
    PriceBoard b;
    std::string log;
    bool active = true;
    b.subscribe([&](const std::string&, int) {
        log += "a";
        if (!active) return;
        active = false;
        CHECK(b.unsubscribe(1));
        for (int i = 0; i < 20; ++i) b.subscribe([&](const std::string&, int) { log += "n"; });
    });
    b.subscribe([&](const std::string&, int) { log += "b"; });
    b.subscribe([&](const std::string&, int) { log += "c"; });
    b.set("X", 1);
    CHECK_EQ(log, std::string("ac"));
    b.set("X", 1);
    CHECK_EQ(log, "acac" + std::string(20, 'n'));
    CHECK_EQ(b.subscribe([](const std::string&, int) {}), 23);
}

TEST(SetInsideOfSet) {
    PriceBoard b;
    std::string log;
    b.subscribe([&](const std::string& s, int p) {
        log += "1" + s + std::to_string(p) + " ";
        if (s == "A") {
            // Enough new symbols to move all entries
            for (int i = 0; i < 3; ++i) b.set(std::string(1, static_cast<char>('B' + i)), i + 1);
            b.remove("A");
        }
    });
    b.subscribe([&](const std::string& s, int p) { log += "2" + s + std::to_string(p) + " "; });
    b.set("A", 9);
    CHECK_EQ(log, std::string("1A9 1B1 2B1 1C2 2C2 1D3 2D3 2A9 "));
    CHECK_EQ(b.price("A"), 0);
    CHECK_EQ(b.size(), 3u);
}

TEST(AListenerThrows) {
    PriceBoard b;
    int calls = 0;
    b.subscribe([&](const std::string&, int p) {
        if (p == 13) throw std::runtime_error("13");
    });
    b.subscribe([&](const std::string&, int) { ++calls; });
    bool thrown = false;
    try {
        b.set("A", 13);
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK_EQ(b.price("A"), 13);
    CHECK_EQ(calls, 0);
    b.set("A", 14);
    CHECK_EQ(calls, 1);
}

TEST(TheTextStaysValid) {
    PriceBoard b;
    const std::string longer = "a symbol that is too long for the small buffer";
    std::vector<std::string> seen;
    std::string shared = longer;
    b.subscribe([&](const std::string&, int) {
        b.remove(longer);
        shared = "overwritten with something else that is long as well";
    });
    b.subscribe([&](const std::string& s, int) { seen.push_back(s); });
    b.set(shared, 1);
    CHECK(seen == std::vector<std::string>{longer});
}
