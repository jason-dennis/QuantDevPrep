#include <optional>

#include "cash_register.h"
#include "test.h"

TEST(SalesAreIndependent) {
    CashRegister r({{"a", {"A", 5}}, {"b", {"B", 7}}});
    r.scan("a");
    CHECK(r.pay(5) == std::optional<long>(0));
    CHECK(!r.take_back("a"));
    CHECK(r.pay(100) == std::nullopt);
    r.scan("b");
    CHECK_EQ(r.total(), 7);
    CHECK(r.pay(6) == std::nullopt);
    CHECK(r.scan("a"));
    CHECK(r.pay(12) == std::optional<long>(0));
}

TEST(FreeProducts) {
    CashRegister r({{"bag", {"Bag", 0}}});
    CHECK(r.pay(0) == std::nullopt);
    r.scan("bag");
    CHECK(r.pay(0) == std::optional<long>(0));
}
