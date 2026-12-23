# The story

The shop now sends parcels to 40 countries, and the prices change every year. Nobody should have to change a program for that. The people from the office want to enter the prices of a country, and the program should simply use them.

# What to build

Write the struct `Zone` with the prices of a country, exactly with these members in this order. All of them are `long`.

- `base`: the price for the country, in cents.
- `free_grams`: this weight is included in the base price.
- `step_grams`: the size of one weight step. Always larger than 0.
- `step_price`: every started step above `free_grams` costs this much, in cents.
- `express_percent`: express adds this percentage to the fee so far, rounded down.

Write the class `FeeCalculator`:

- `FeeCalculator(other_countries)` creates a calculator. `other_countries` is the `Zone` for all countries that have no zone of their own.
- `set_zone(country, zone)` sets the zone of one country. If it already has one, it is replaced.
- `explain(parcel)` returns the parts of the fee, with the same names, the same order and the same rules as in stage 1.
- `fee(parcel)` returns the sum of all parts.

And one function:

- `FeeCalculator legacy_calculator()` returns a calculator that has exactly the prices of the old function.

The function `explain_fee` from stage 1 is not needed any more.

# The rules

- For every parcel, `legacy_calculator().fee(parcel)` is the same as `legacy_fee(parcel)`.
- The rules for insurance, fragile parcels and members are the same for all countries. Their numbers can stay in the code.
- There is no minimum for the fee.

# Example

```
FeeCalculator c({9000, 0, 1000, 500, 100});
c.set_zone("DE", {2000, 1000, 250, 100, 25});

c.explain({"DE", 1300, 0, true})
    -> base 2000, weight 200, express 550
c.fee({"JP", 1, 0})
    -> 9500
```

For Germany, 300 grams are above the limit. This is one full step and one started step.

# What I will ask

- The office enters a wrong number, for example a step of 0 grams. Where would you check that?
- A price changes on January 1. How do you make sure that old invoices can still be calculated?
