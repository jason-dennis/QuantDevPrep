# The story

Every team has a wish now. Marketing wants a discount in December. Finance wants to add tax at the end. Another shop uses our code, but has no members. If all of this goes into our class, we soon have the next knot. So the class should only know that there are steps, one after the other.

# What to build

```
using Step = std::function<long(const Parcel&, const Zone&, long)>;
```

A step gets the parcel, the zone of its country and the fee so far, and returns what it adds. This can be negative.

`FeeCalculator` gets two more methods:

- `void add_step(name, step, before = "")` adds a step. `name` is also the name of its part. Without `before`, the new step is the last one. Otherwise, it is placed directly before the step with the name `before`.
- `bool remove_step(name)` removes the step with this name. It returns `true`, or `false` if there is none.

A new `FeeCalculator` already has the six steps from before, with the same names and in the same order: `base`, `weight`, `express`, `insurance`, `fragile`, `member`. They can be removed like all others.

# The rules

- `explain` and `fee` run all steps in their order. The first one gets 0 as the fee so far. A step that returns 0 is not in the list.
- `add_step` throws `std::invalid_argument` if `name` is empty or already used, or if there is no step with the name `before`. Then nothing changes.
- A removed step can be added again.
- A copy of a calculator has its own steps.
- Everything from stage 2 is still true.

# Example

```
FeeCalculator c = legacy_calculator();
c.add_step("tax", [](const Parcel&, const Zone&, long fee) {
    return fee * 19 / 100;
});
c.add_step("december", [](const Parcel&, const Zone&, long) {
    return -100L;
}, "member");
c.remove_step("fragile");

c.explain({"RO", 100, 0, false, true, true})
    -> base 1500, december -100, member -140, tax 239
```

# What I will ask

- The order of the steps changes the result. How would you prevent mistakes with that?
- When is a list of steps too much, and a simple function better?
