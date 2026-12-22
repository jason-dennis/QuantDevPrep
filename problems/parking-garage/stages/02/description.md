Now people have to pay. Every city has its own rules and they change every year, so I want to add a new rule without touching `Garage`.

# What I need

- `park` gets an optional third parameter, `Minutes now`, with the default 0.
- `checkout(ticket_id, now)` frees the spot and returns the fee, or `nullopt` for an unknown ticket.
- `leave` keeps working and charges nothing.
- A second constructor, `Garage(levels, pricing)`. Without a pricing policy, everything is free.

```
using Minutes = std::int64_t;
using Cents = std::int64_t;

class PricingPolicy {
public:
    virtual ~PricingPolicy() = default;
    virtual Cents fee(Vehicle vehicle, Minutes stay) const = 0;
};

HourlyPricing(std::array<Cents, 3> per_hour)
GracePeriod(std::unique_ptr<const PricingPolicy> inner, Minutes free)
DailyCap(std::unique_ptr<const PricingPolicy> inner, Cents cap)

Garage(const std::vector<LevelPlan>&, std::unique_ptr<const PricingPolicy>)
std::optional<Cents> checkout(std::uint64_t ticket_id, Minutes now)
```

# The rules

- `HourlyPricing` charges every started hour, with one price per vehicle type in the order of the enum. 60 minutes are one hour, 61 minutes are two, and 0 minutes cost nothing.
- `GracePeriod` makes a stay of up to `free` minutes free. A longer stay pays for all of it, from the first minute.
- `DailyCap` limits what every 24 hours cost, counted from the entry. The remaining part of a day is limited too.
- The rules can be combined, for example a grace period around a daily cap around an hourly price.
