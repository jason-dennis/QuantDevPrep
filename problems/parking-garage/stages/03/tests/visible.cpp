#include <string>
#include <vector>

#include "garage.h"
#include "test.h"

TEST(OnlyChangesAreReported) {
    Garage g({{.medium = 2}});
    std::vector<std::string> log;
    g.on_availability([&](SpotSize s, bool available) {
        CHECK(s == SpotSize::Medium);
        log.push_back(available ? "free" : "full");
    });
    const auto a = g.park("A", Vehicle::Car);
    CHECK(log.empty());
    const auto b = g.park("B", Vehicle::Car);
    CHECK_EQ(log, (std::vector<std::string>{"full"}));
    g.leave(a->id);
    g.leave(b->id);
    CHECK_EQ(log, (std::vector<std::string>{"full", "free"}));
}

TEST(ListenersSeeTheNewState) {
    Garage g({{.large = 1}});
    std::vector<int> seen;
    g.on_availability([&](SpotSize s, bool) { seen.push_back(g.free_spots(s)); });
    const auto t = g.park("A", Vehicle::Truck);
    g.leave(t->id);
    CHECK_EQ(seen, (std::vector<int>{0, 1}));
}
