#include <string>

#include "cash_register.h"
#include "test.h"

TEST(ReceiptOfTheExample) {
    CashRegister r({{"10", {"Milk", 129}}, {"11", {"Bread", 350}}});
    CHECK_EQ(r.receipt(), std::string());
    r.scan("10");
    r.scan("11");
    r.scan("10");
    r.pay(1000);
    const std::string expected =
        "2 x Milk                  2.58\n"
        "Bread                     3.50\n"
        "------------------------------\n"
        "TOTAL                     6.08\n"
        "CASH                     10.00\n"
        "CHANGE                    3.92\n";
    CHECK_EQ(r.receipt(), expected);
    r.scan("11");
    CHECK_EQ(r.receipt(), expected);
}
