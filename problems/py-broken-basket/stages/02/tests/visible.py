from basket import Basket, PercentOff, ThreeForTwo, Voucher
from qdp_test import check_eq


def test_example():
    b = Basket()
    b.add("tea", 300, 7)
    b.add_discount(ThreeForTwo("tea"))
    check_eq(b.total(), 1500)
    b.add_discount(PercentOff(10))
    check_eq(b.total(), 1350)
    b.add_discount(Voucher(500, 2000))
    check_eq(b.total(), 850)
    check_eq(b.total(), 850)
