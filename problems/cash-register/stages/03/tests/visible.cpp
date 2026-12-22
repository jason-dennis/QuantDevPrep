#include <memory>
#include <string>

#include "cash_register.h"
#include "test.h"

TEST(TwoOffers) {
    CashRegister r({{"10", {"Milk", 129}}, {"11", {"Bread", 350}}});
    r.add_offer(std::make_unique<MultiBuy>("Milk week", "10", 3, 2));
    r.add_offer(std::make_unique<PercentOff>("Big sale", 10, 700));
    r.scan("10");
    r.scan("10");
    CHECK_EQ(r.total(), 258);
    r.scan("10");
    CHECK_EQ(r.total(), 258);
    r.scan("11");
    CHECK_EQ(r.total(), 3 * 129 + 350 - 129 - 73);
    r.pay(1000);
    CHECK_EQ(r.receipt(), std::string("3 x Milk                  3.87\n"
                                      "Bread                     3.50\n"
                                      "Milk week                -1.29\n"
                                      "Big sale                 -0.73\n"
                                      "------------------------------\n"
                                      "TOTAL                     5.35\n"
                                      "CASH                     10.00\n"
                                      "CHANGE                    4.65\n"));
}
