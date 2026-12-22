#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "cash_register.h"
#include "test.h"

namespace {
class Voucher : public Offer {
public:
    explicit Voucher(long amount) : amount_(amount) {}
    std::string name() const override { return "Voucher"; }
    long discount(const std::vector<Line>&) const override { return amount_; }

private:
    long amount_;
};

bool refused(const std::function<void()>& call) {
    try {
        call();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}
}  // namespace

TEST(BadOffers) {
    CHECK(refused([] { MultiBuy("x", "a", 0, 0); }));
    CHECK(refused([] { MultiBuy("x", "a", 2, 3); }));
    CHECK(refused([] { MultiBuy("x", "a", 2, -1); }));
    CHECK(refused([] { PercentOff("x", 101, 0); }));
    CHECK(refused([] { PercentOff("x", -1, 0); }));
}

TEST(CompleteGroupsOnly) {
    const MultiBuy offer("x", "a", 5, 3);
    CHECK_EQ(offer.discount({{"a", "A", 10, 4}}), 0);
    CHECK_EQ(offer.discount({{"b", "B", 10, 5}, {"a", "A", 10, 14}}), 40);
    CHECK_EQ(offer.discount({}), 0);
}

TEST(PercentIsRoundedDown) {
    const PercentOff offer("x", 33, 100);
    CHECK_EQ(offer.discount({{"a", "A", 99, 1}}), 0);
    CHECK_EQ(offer.discount({{"a", "A", 50, 2}}), 33);
    CHECK_EQ(offer.discount({{"a", "A", 101, 1}}), 33);
}

TEST(NeverBelowZero) {
    CashRegister r({{"a", {"A", 300}}});
    r.add_offer(std::make_unique<Voucher>(200));
    r.add_offer(std::make_unique<Voucher>(0));
    r.add_offer(std::make_unique<Voucher>(500));
    r.add_offer(std::make_unique<Voucher>(1));
    r.scan("a");
    CHECK_EQ(r.total(), 0);
    CHECK(r.pay(0) == std::optional<long>(0));
    CHECK_EQ(r.receipt().substr(0, 124), std::string("A                         3.00\n"
                                                     "Voucher                  -2.00\n"
                                                     "Voucher                  -1.00\n"
                                                     "------------------------------\n"));
}

TEST(OffersStayForTheNextSale) {
    CashRegister r({{"a", {"A", 300}}});
    r.scan("a");
    r.add_offer(std::make_unique<Voucher>(100));
    CHECK_EQ(r.total(), 200);
    r.pay(200);
    CHECK_EQ(r.total(), 0);
    r.scan("a");
    CHECK_EQ(r.total(), 200);
}
