#include <map>
#include <optional>
#include <string>

#include "cash_register.h"
#include "test.h"

namespace {
const std::map<std::string, Product> kProducts{{"10", {"Milk", 129}}, {"11", {"Bread", 350}}};
}

TEST(OneSale) {
    CashRegister r(kProducts);
    CHECK(r.scan("10"));
    CHECK(r.scan("11"));
    CHECK(r.scan("10"));
    CHECK(!r.scan("99"));
    CHECK_EQ(r.total(), 608);
    CHECK(r.pay(600) == std::nullopt);
    CHECK_EQ(r.total(), 608);
    CHECK(r.pay(1000) == std::optional<long>(392));
    CHECK_EQ(r.total(), 0);
}

TEST(TakeBack) {
    CashRegister r(kProducts);
    CHECK(!r.take_back("10"));
    r.scan("10");
    r.scan("10");
    CHECK(r.take_back("10"));
    CHECK_EQ(r.total(), 129);
    CHECK(r.take_back("10"));
    CHECK(!r.take_back("10"));
    CHECK(r.pay(1000) == std::nullopt);
}
