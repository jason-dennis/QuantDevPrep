From time to time, a technician opens the machine to take money out. While the machine is in service mode, customers must not be able to do anything.

# What to build

Add three methods to `VendingMachine`, and the value `Status::OutOfService`:

- `bool start_service()` starts service mode and returns `true`. It returns `false` and changes nothing if service mode is already on, or if a customer has money in the machine, so the balance is not 0.
- `bool end_service()` ends service mode and returns `true`. It returns `false` if the machine is not in service mode.
- `int collect(int keep)` takes coins out of the machine. Of every coin type, up to `keep` coins stay inside, so that there is still change. All other coins are taken out. It returns the total value of the coins taken, in cents. `keep` is never negative. Outside service mode, it throws `std::logic_error` and takes nothing.

A new machine is not in service mode.

# What customers can do in service mode

- `insert` returns `false` for every coin.
- `select` returns `OutOfService` for every slot, even for one that does not exist.
- `cancel` returns an empty list.

`load`, `add_coins`, `balance` and `coin_count` work in both modes.

# Example

```
m.add_coins(100, 5);
m.add_coins(20, 2);
m.start_service()  -> true
// two of the 100s; the two 20s stay
m.collect(3)       -> 200
m.coin_count(100)  -> 3
m.coin_count(20)   -> 2
m.collect(3)       -> 0
// everything that is left
m.collect(0)       -> 340
m.end_service()    -> true
```
