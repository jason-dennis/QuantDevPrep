#include <chrono>
#include <thread>

#include "conflator.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(WaitWakesUpForAnUpdate) {
    Conflator c;
    std::thread feed([&] {
        std::this_thread::sleep_for(20ms);
        c.publish(3, {1, 2});
    });
    const auto u = c.wait(5s);
    feed.join();
    CHECK(u.has_value());
    CHECK_EQ(u->symbol, 3u);
}

TEST(WaitGivesUp) {
    Conflator c;
    const auto start = std::chrono::steady_clock::now();
    CHECK(!c.wait(30ms).has_value());
    CHECK(std::chrono::steady_clock::now() - start >= 30ms);
}

TEST(CloseLetsTheRestOut) {
    Conflator c;
    c.publish(1, {1, 2});
    c.close();
    c.publish(2, {1, 2});
    CHECK_EQ(c.wait(5s)->symbol, 1u);
    CHECK(!c.wait(5s).has_value());
    CHECK(!c.poll().has_value());
}
