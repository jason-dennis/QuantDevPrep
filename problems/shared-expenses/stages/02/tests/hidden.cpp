#include <optional>
#include <vector>

#include "expenses.h"
#include "test.h"

using Shares = std::optional<std::vector<long>>;

TEST(WeightsThatCannotBeUsed) {
    CHECK(WeightSplit({1, 2}).shares(100, 3) == std::nullopt);
    CHECK(WeightSplit({1, -1, 1}).shares(100, 3) == std::nullopt);
    CHECK(WeightSplit({0, 0}).shares(100, 2) == std::nullopt);
    CHECK(WeightSplit({}).shares(100, 0) == std::nullopt);
}

TEST(CentsGoToPeopleWithAWeight) {
    CHECK(WeightSplit({0, 1, 0, 1, 1}).shares(5, 5) == Shares({0, 2, 0, 2, 1}));
    CHECK(WeightSplit({3, 3, 1}).shares(1, 3) == Shares({1, 0, 0}));
    CHECK(WeightSplit({1, 1, 5}).shares(100, 3) == Shares({15, 14, 71}));
}

TEST(ExactAmountsThatCannotBeUsed) {
    CHECK(ExactSplit({50, 50}).shares(100, 1) == std::nullopt);
    CHECK(ExactSplit({150, -50}).shares(100, 2) == std::nullopt);
    CHECK(ExactSplit({100, 0}).shares(100, 2) == Shares({100, 0}));
}

namespace {
// The first person pays everything.
class FirstPays : public Split {
public:
    std::optional<std::vector<long>> shares(long amount, std::size_t people) const override {
        std::vector<long> result(people, 0);
        result[0] = amount;
        return result;
    }
};
}  // namespace

TEST(ARuleFromOutside) {
    Wallet w;
    for (const char* name : {"a", "b", "c"}) w.add_person(name);
    CHECK(w.pay("a", 90, {"b", "c"}, FirstPays()));
    CHECK_EQ(w.balance("b"), -90);
    CHECK_EQ(w.balance("c"), 0);
    CHECK(!w.pay("a", 90, {"b", "b"}, FirstPays()));
}
