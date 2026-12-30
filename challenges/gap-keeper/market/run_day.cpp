#include <queue>
#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

namespace {
struct Arrival {
    std::int64_t time;
    std::int64_t packet;
    int line;  // 0 is A, 1 is B, 2 is an answer
    bool operator>(const Arrival& other) const {
        return time != other.time ? time > other.time : packet != other.packet ? packet > other.packet : line > other.line;
    }
};

// Loses single packets, sometimes many after each other, and rarely everything for a while.
struct Line {
    double delay, shake;
    double slow = 0;
    int bad = 0, dead = 0;

    // The delay of the next packet, or -1 if it is lost
    double next(qdp::Random& random) {
        const double burst = random.uniform(), death = random.uniform(), lost = random.uniform();
        const double length = random.exponential(1), extra = random.exponential(1), wave = random.normal();
        if (burst < 0.0015) bad = static_cast<int>(1 + 12 * length);
        if (death < 0.000015) dead = static_cast<int>(3'000 * length);
        slow = std::max(0.0, 0.995 * slow + 1.0 * wave);
        if (dead > 0) {
            --dead;
            return -1;
        }
        const bool gone = lost < (bad > 0 ? 0.6 : 0.002);
        if (bad > 0) --bad;
        return gone ? -1 : delay + slow + shake * extra;
    }
};
}  // namespace

qdp::DayResult run_day(std::uint64_t seed) {
    constexpr std::int64_t kPackets = 200'000;
    qdp::Random random(seed);
    qdp::Random answers(seed + 1);  // of its own, so that the lines are the same for every strategy
    Strategy strategy;
    Line lines[2] = {{5 + 5 * random.uniform(), 2}, {15 + 40 * random.uniform(), 4}};
    const double answer_delay = 200 + 200 * random.uniform();
    std::priority_queue<Arrival, std::vector<Arrival>, std::greater<>> arrivals;
    std::vector<char> here(static_cast<std::size_t>(kPackets) + 1, 0);
    std::vector<char> asked(static_cast<std::size_t>(kPackets) + 1, 0);
    std::vector<std::int64_t> first(static_cast<std::size_t>(kPackets) + 1, 0);
    double sent_at = 0;
    std::int64_t created = 0, missing = 0, since = 0;
    std::int64_t last[2] = {-1, -1}, last_time[2] = {0, 0};
    double delay = 0, asks = 0, skips = 0;
    int waiting = 0;
    bool open = false;
    std::vector<double> chart;
    const auto create = [&] {
        // Often many packets come together, and then nothing for a while.
        sent_at += random.chance(0.7) ? random.exponential(1.5) : random.exponential(40);
        for (int l = 0; l < 2; ++l) {
            const double d = lines[l].next(random);
            if (d >= 0) arrivals.push({static_cast<std::int64_t>(sent_at + d), created, l});
        }
        ++created;
    };
    // Everything that is not missing any more goes on, in the right order.
    const auto release = [&](std::int64_t now) {
        while (missing < kPackets && here[static_cast<std::size_t>(missing)]) {
            const std::size_t m = static_cast<std::size_t>(missing);
            if (open) {
                delay += static_cast<double>(now - first[m]);
                if (waiting > 0) --waiting;
            }
            ++missing;
            if (missing % 1'000 == 0) chart.push_back(-(delay + asks * kAskCost + skips * kSkipCost) / 1'000);
        }
        open = waiting > 0;
        if (open) since = now;
    };
    while (missing < kPackets) {
        // No packet that is created later can arrive before this time.
        while (created < kPackets && (arrivals.empty() || sent_at <= static_cast<double>(arrivals.top().time))) create();
        if (arrivals.empty()) break;  // the end of the day
        const Arrival arrival = arrivals.top();
        arrivals.pop();
        const std::int64_t now = arrival.time;
        const std::size_t p = static_cast<std::size_t>(arrival.packet);
        if (arrival.line < 2) {
            last[arrival.line] = std::max(last[arrival.line], arrival.packet);
            last_time[arrival.line] = now;
        }
        if (!here[p] && arrival.packet >= missing) {
            here[p] = 1;
            first[p] = now;
            if (arrival.packet == missing) {
                release(now);
            } else {
                if (!open) since = now;
                open = true;
                ++waiting;
            }
        }
        while (open) {
            const std::size_t m = static_cast<std::size_t>(missing);
            const Action action = strategy.on_gap({now, missing, since, waiting, last[0], last[1], last_time[0], last_time[1], asked[m] != 0});
            if (action == Action::Wait) break;
            if (action == Action::Ask) {
                if (asked[m]) throw std::runtime_error("on_gap: you have already asked for this packet");
                ++asks;
                const std::int64_t when = now + static_cast<std::int64_t>(answer_delay * (0.8 + answers.exponential(0.2)));
                // The answer contains everything that is missing until now.
                for (std::int64_t k = missing; k < std::max(last[0], last[1]); ++k) {
                    const std::size_t i = static_cast<std::size_t>(k);
                    if (here[i] || asked[i]) continue;
                    asked[i] = 1;
                    arrivals.push({when, k, 2});
                }
                break;
            }
            if (action != Action::Skip) throw std::runtime_error("on_gap: this is not an action");
            ++skips;
            here[m] = 1;
            first[m] = now;
            release(now);
        }
    }
    const double n = static_cast<double>(kPackets);
    return {-(delay + asks * kAskCost + skips * kSkipCost) / n,
            {{"Delay per packet", delay / n}, {"Asked", asks}, {"Skipped", skips}},
            chart};
}
