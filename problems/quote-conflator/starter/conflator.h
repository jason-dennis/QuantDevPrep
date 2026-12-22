#pragma once
#include <cstdint>
#include <optional>

using SymbolId = std::uint32_t;

struct Quote {
    std::int64_t bid;  // the best price somebody pays
    std::int64_t ask;  // the best price somebody sells for

    friend bool operator==(const Quote&, const Quote&) = default;
};

// What the strategy gets from poll.
struct Update {
    SymbolId symbol;
    Quote quote;
};

class Conflator {
public:
    // Called by the feed. Replaces an older quote of this symbol that is still waiting.
    void publish(SymbolId symbol, const Quote& quote) {
        (void)symbol;
        (void)quote;
    }

    // Called by the strategy. Removes the update of the symbol that has waited longest
    // and returns it, or nullopt if nothing is waiting.
    std::optional<Update> poll() { return std::nullopt; }

    // The number of symbols that are waiting.
    std::size_t pending() const { return 0; }
};
