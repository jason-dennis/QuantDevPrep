#include <algorithm>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "taxi_rank.h"
#include "test.h"

using Lanes = std::vector<std::vector<std::string>>;

TEST(AWholeLaneIsGone) {
    TaxiRank rank({2, 2, 3});
    const std::vector<std::pair<const char*, Seconds>> taxis{{"a", 10}, {"b", 90}, {"c", 10}, {"d", 10},
                                                             {"e", 50}, {"f", 70}, {"g", 60}};
    for (const auto& [plate, end] : taxis) CHECK(rank.arrive(0, plate, end));
    CHECK(rank.lanes(10) == (Lanes{{"f", "b"}, {"e", "g"}, {}}));
}

TEST(ArriveIntoAPlaceThatJustBecameFree) {
    TaxiRank rank({1});
    CHECK(rank.arrive(0, "a", 10));
    CHECK(!rank.arrive(9, "b", 20));
    CHECK(rank.arrive(10, "b", 20));
    CHECK(!rank.arrive(19, "a", 30));
    CHECK(rank.arrive(20, "a", 30));
}

// The rules, written down as simply as possible
TEST(CompareWithTheRules) {
    using Taxi = std::pair<Seconds, std::string>;
    std::mt19937 random(6);
    for (int round = 0; round < 200; ++round) {
        std::vector<std::size_t> places;
        for (std::size_t i = 0; i < 1 + random() % 4; ++i) places.push_back(1 + random() % 4);
        TaxiRank rank(places);
        std::vector<std::vector<Taxi>> lanes(places.size());
        Seconds now = 0;
        const auto move_up = [&] {
            for (std::size_t i = 0; i < lanes.size(); ++i)
                for (std::size_t k = i + 1; k < lanes.size();) {
                    if (lanes[i].size() == places[i]) break;
                    if (lanes[k].empty()) {
                        ++k;
                        continue;
                    }
                    const auto last = std::max_element(lanes[k].begin(), lanes[k].end());
                    lanes[i].push_back(*last);
                    lanes[k].erase(last);
                }
        };
        for (int step = 0; step < 80; ++step) {
            now += static_cast<Seconds>(random() % 4);
            for (auto& lane : lanes) std::erase_if(lane, [&](const Taxi& t) { return t.first <= now; });
            move_up();
            if (random() % 3 == 0) {
                std::string expected;
                if (!lanes[0].empty()) {
                    const auto first = std::min_element(lanes[0].begin(), lanes[0].end());
                    expected = first->second;
                    lanes[0].erase(first);
                    move_up();
                }
                CHECK_EQ(rank.depart(now).value_or(""), expected);
            } else {
                const Taxi taxi{now + 1 + static_cast<Seconds>(random() % 40), std::to_string(random() % 30)};
                bool known = false;
                for (const auto& lane : lanes)
                    for (const Taxi& t : lane) known |= t.second == taxi.second;
                bool expected = false;
                for (std::size_t i = 0; i < lanes.size() && !known && !expected; ++i)
                    if (lanes[i].size() < places[i]) {
                        lanes[i].push_back(taxi);
                        expected = true;
                    }
                CHECK_EQ(rank.arrive(now, taxi.second, taxi.first), expected);
            }
            Lanes plates;
            for (auto lane : lanes) {
                std::sort(lane.begin(), lane.end());
                plates.emplace_back();
                for (const Taxi& t : lane) plates.back().push_back(t.second);
            }
            CHECK(rank.lanes(now) == plates);
        }
    }
}

TEST(ManyShiftsEnd) {
    TaxiRank rank({10, 1'000, 100'000});
    int waiting = 0;
    for (int i = 0; i < 200'000; ++i) {
        if (rank.arrive(i, std::to_string(i), i + 1 + i * 7'919LL % 60'000)) ++waiting;
        if (i % 5 == 0 && rank.depart(i)) --waiting;
    }
    CHECK(waiting > 0);
    CHECK(!rank.depart(1'000'000).has_value());
}
