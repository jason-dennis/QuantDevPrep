#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

using Minutes = std::int64_t;

class NightPlan {
public:
    // length: how long the night is. It goes from 0 to length.
    explicit NightPlan(Minutes length) { (void)length; }

    // start and end: minutes since the beginning of the night
    bool add(const std::string& name, Minutes start, Minutes end) {
        (void)name;
        (void)start;
        (void)end;
        return false;
    }

    // Removes the job with this name.
    bool remove(const std::string& name) {
        (void)name;
        return false;
    }

    // The longest time without any job, in minutes
    Minutes longest_quiet() const { return 0; }
};
