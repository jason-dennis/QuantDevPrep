from basket import Basket, PercentOff, ThreeForTwo, Voucher
from qdp_test import check_eq


class Presents:
    def parts(self, items, left):
        return [("birthday", 300), ("nothing", 0), ("loyal customer", left // 2), ("too much", 10_000), ("later", 5)]


def test_several_parts():
    b = Basket()
    b.add("x", 1000)
    b.add("free", 0, 2)
    b.add_discount(Presents())
    check_eq(b.receipt(), [("1 x x", 1000), ("2 x free", 0), ("birthday", -300), ("loyal customer", -500), ("too much", -200)])
    check_eq(b.total(), 0)
    b.add_discount(Voucher(5))
    check_eq(len(b.receipt()), 5)


def test_no_lines_for_nothing():
    b = Basket()
    check_eq(b.receipt(), [])
    check_eq(b.total(), 0)
    b.add("a", 99, 2)
    for discount in (ThreeForTwo("a"), PercentOff(0), Voucher(7, 199)):
        b.add_discount(discount)
    check_eq(b.receipt(), [("2 x a", 198)])


def test_the_total_is_the_receipt():
    for price in (1, 333, 1999):
        for count in (1, 3, 10):
            b = Basket()
            b.add("a", price, count)
            b.add("b", 45, 3)
            for discount in (PercentOff(15), ThreeForTwo("b"), Voucher(250, 500), PercentOff(33)):
                b.add_discount(discount)
                check_eq(b.total(), sum(line.amount for line in b.receipt()))
