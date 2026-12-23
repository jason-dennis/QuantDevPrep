from basket import Basket, PercentOff, ThreeForTwo, Voucher
from qdp_test import check_eq


def test_example():
    b = Basket()
    b.add("tea", 300, 7)
    for discount in (ThreeForTwo("tea"), PercentOff(10), Voucher(500, 2000)):
        b.add_discount(discount)
    check_eq(b.receipt(), [("7 x tea", 2100), ("three for two: tea", -600), ("percent off", -150), ("voucher", -500)])
    check_eq(b.total(), 850)
    check_eq(b.receipt()[0].text, "7 x tea")
