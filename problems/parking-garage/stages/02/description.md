Now people have to pay when they leave. Every city has its own price rules, and they change every year. I want to add a new rule without touching `Garage`.

So the price rules get their own classes. They share one interface, `PricingPolicy`, and `Garage` only knows this interface.

# What to build

```
using Minutes = std::int64_t;
using Cents = std::int64_t;

class PricingPolicy {
public:
    virtual ~PricingPolicy() = default;
    virtual Cents fee(Vehicle vehicle,
                      Minutes stay) const = 0;
};
```

`fee` returns the price for a vehicle that stayed `stay` minutes. Write three policies:

```
HourlyPricing(std::array<Cents, 3> per_hour)

GracePeriod(
    std::unique_ptr<const PricingPolicy> inner,
    Minutes free)

DailyCap(
    std::unique_ptr<const PricingPolicy> inner,
    Cents cap)
```

And extend `Garage`. The constructor from stage 1 stays.

```
Garage(const std::vector<LevelPlan>& levels,
       std::unique_ptr<const PricingPolicy> pricing)

std::optional<Ticket> park(const std::string& plate,
                           Vehicle vehicle,
                           Minutes now = 0)

std::optional<Cents> checkout(
    std::uint64_t ticket_id, Minutes now)
```

- `now` is the current time in minutes, counted from any fixed moment. Only differences matter. A checkout is never earlier than its `park`.
- `park` works as before and also remembers the time of arrival.
- `checkout` frees the spot, like `leave`, and returns the fee. The stay is the time of the checkout minus the time of arrival. It returns `nullopt` and changes nothing if the ticket does not exist or was already used.
- `leave` still works and charges nothing.
- With the constructor from stage 1 there is no policy, and `checkout` returns 0.
- The price depends on the vehicle, not on the size of its spot.

# The policies

`HourlyPricing` charges for every started hour. `per_hour` has the price of one hour for a motorcycle, a car and a truck, in this order, like the enum `Vehicle`.

- 0 minutes cost nothing.
- 1 to 60 minutes are one hour, 61 to 120 minutes are two hours, and so on.

`GracePeriod` makes short stays free.

- A stay of up to `free` minutes, including exactly `free`, costs 0.
- A longer stay costs what `inner` says for the whole stay. The free minutes are not subtracted.

`DailyCap` limits the price of each day.

- The stay is split into full days of 24 hours, counted from the arrival, and a rest that is shorter than a day.
- `inner` is asked for the price of each part on its own, and each of these prices is at most `cap`.
- The fee is the sum of all parts.

`inner` is always another policy, so the rules can be combined in any order. For example, a grace period can contain a daily cap that contains an hourly price.

# Example

A car costs 200 cents per hour, and the daily cap is 1500 cents:

```
stay  5 hours: 5 * 200 = 1000           -> 1000
stay 20 hours: 20 * 200 = 4000, capped  -> 1500
stay 25 hours: 1500 for the full day
               plus 200 for 1 hour      -> 1700
```
