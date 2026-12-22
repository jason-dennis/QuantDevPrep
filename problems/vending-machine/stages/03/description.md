A technician opens the machine to take money out. While that happens, customers must not be able to do anything.

# What I need

- `start_service()` returns `false` if service has already started or if a customer has money in the machine. Nobody should lose their coins.
- `end_service()` returns `false` if the machine is not in service.
- In service, `insert` returns `false`, `select` returns the new status `OutOfService` before any other check, and `cancel` returns nothing.
- `collect(keep)` takes out coins but leaves up to `keep` of every type, so that there is still change. It returns the amount taken. Outside service it throws `std::logic_error`.
- `load`, `add_coins`, `balance` and `coin_count` work in both modes.
