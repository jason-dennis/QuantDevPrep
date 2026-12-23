// The library of the manufacturer. You cannot change it.
#pragma once
#include <set>
#include <string>

namespace device {

struct State {
    std::set<int> open;       // the numbers of all open devices
    int limit = 1'000;        // so many devices can be open at the same time
    int wrong_closes = 0;     // how often close was called with a wrong number
    std::string written;      // everything that was written, for the tests
};

inline State& state() {
    static State s;
    return s;
}

// Opens a device and returns its number: the smallest one that is free,
// beginning with 0. Returns -1 if it does not work.
inline int open(const std::string& name) {
    State& s = state();
    if (name.empty() || static_cast<int>(s.open.size()) >= s.limit) return -1;
    int number = 0;
    while (s.open.contains(number)) ++number;
    s.open.insert(number);
    return number;
}

// Every device that was opened must be closed exactly once.
inline void close(int number) {
    if (state().open.erase(number) == 0) ++state().wrong_closes;
}

// Returns false if the device is not open or if the text is "broken".
inline bool write(int number, const std::string& text) {
    if (!state().open.contains(number) || text == "broken") return false;
    state().written += std::to_string(number) + ":" + text + " ";
    return true;
}

}  // namespace device
