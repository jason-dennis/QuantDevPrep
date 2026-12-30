#pragma once
#include "market.h"

// Waits for the slower line as long as it makes sense, and only then asks.
class Strategy {
public:
    Action on_gap(const Gap& gap) {
        if (gap.asked) return Action::Wait;
        // Packets can overtake each other, so a line has only lost a packet when it is a bit further.
        const bool a_lost_it = gap.last_a > gap.missing + kOvertake;
        const bool b_lost_it = gap.last_b > gap.missing + kOvertake;
        // Far behind the other one, a line is dead, and we do not wait for it.
        const bool a_is_dead = gap.last_b > gap.last_a + kFarBehind;
        const bool b_is_dead = gap.last_a > gap.last_b + kFarBehind;
        const bool nothing_comes = (a_lost_it || a_is_dead) && (b_lost_it || b_is_dead);
        const bool too_long = gap.time - gap.since > kPatience;
        return nothing_comes || too_long ? Action::Ask : Action::Wait;
    }

private:
    static constexpr int kOvertake = 5;
    static constexpr int kFarBehind = 30;
    static constexpr int kPatience = 60;
};
