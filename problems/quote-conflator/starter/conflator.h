#pragma once
#include <cstdint>
#include <optional>

using SymbolId = std::uint32_t;

struct Quote {
    std::int64_t bid;
    std::int64_t ask;

    friend bool operator==(const Quote&, const Quote&) = default;
};

struct Update {
    SymbolId symbol;
    Quote quote;
};

class Conflator {
public:
    void publish(SymbolId symbol, const Quote& quote) {
        (void)symbol;
        (void)quote;
    }

    std::optional<Update> poll() { return std::nullopt; }

    std::size_t pending() const { return 0; }
};
