#include <string>

#include "cash_register.h"
#include "test.h"

TEST(LongNamesAndSmallAmounts) {
    CashRegister r({{"a", {"Extremely long name of a product", 5}},
                    {"b", {"Exactly twenty-five chars", 100}},
                    {"c", {"Exactly twenty-six chars!!", 100}}});
    for (const char* code : {"a", "b", "c", "c"}) r.scan(code);
    r.pay(305);
    CHECK_EQ(r.receipt(), std::string("Extremely long name of a  0.05\n"
                                      "Exactly twenty-five chars 1.00\n"
                                      "2 x Exactly twenty-six ch 2.00\n"
                                      "------------------------------\n"
                                      "TOTAL                     3.05\n"
                                      "CASH                      3.05\n"
                                      "CHANGE                    0.00\n"));
}

TEST(ProductsThatWereTakenBack) {
    CashRegister r({{"a", {"A", 10}}, {"b", {"B", 20}}, {"c", {"C", 40}}});
    for (const char* code : {"a", "b", "c"}) r.scan(code);
    r.take_back("a");
    r.take_back("c");
    r.scan("a");
    CHECK(!r.pay(29).has_value());
    CHECK_EQ(r.receipt(), std::string());
    r.pay(100'000);
    CHECK_EQ(r.receipt().substr(0, 62), std::string("B                         0.20\n"
                                                    "A                         0.10\n"));
}
