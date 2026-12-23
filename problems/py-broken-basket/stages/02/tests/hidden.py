from basket import Basket, PercentOff, ThreeForTwo, Voucher
from qdp_test import check_eq


def basket(*discounts, price=999, count=1):
    b = Basket()
    b.add("x", price, count)
    for d in discounts:
        b.add_discount(d)
    return b


def test_order_and_rounding():
    check_eq(basket(PercentOff(50), Voucher(100)).total(), 399)
    check_eq(basket(Voucher(100), PercentOff(50)).total(), 449)
    check_eq(basket(PercentOff(10)).total(), 899)
    check_eq(basket(PercentOff(100), PercentOff(100)).total(), 0)
    check_eq(basket(PercentOff(0)).total(), 999)


def test_never_negative():
    check_eq(basket(Voucher(5000)).total(), 0)
    check_eq(basket(Voucher(998), Voucher(998), PercentOff(10)).total(), 0)
    check_eq(Basket().total(), 0)


def test_minimum():
    check_eq(basket(Voucher(100, 999)).total(), 899)
    check_eq(basket(Voucher(100, 1000)).total(), 999)
    check_eq(basket(PercentOff(90), Voucher(10, 999)).total(), 89)


def test_items_that_come_later():
    b = basket(ThreeForTwo("y"), ThreeForTwo("x"))
    check_eq(b.total(), 999)
    b.add("x", 100, 1)
    b.add("x", 100, 4)
    check_eq(b.total(), 400)
    b.add("y", 10, 3)
    check_eq(b.total(), 420)


def test_own_discount_and_merge():
    class OneCentEach:
        def amount(self, items, left):
            return sum(count for _, count in items.values())

    a = basket(OneCentEach(), count=2)
    check_eq(a.total(), 1996)
    b = basket(PercentOff(100), count=3)
    a.merge(b)
    check_eq(a.total(), 999 * 5 - 5)
    check_eq(b.total(), 0)
