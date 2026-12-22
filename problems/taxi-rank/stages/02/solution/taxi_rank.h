#pragma once
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using Seconds = std::int64_t;

class TaxiRank {
public:
    // The number of places in every lane, starting with the front lane
    explicit TaxiRank(std::vector<std::size_t> places) : places_(std::move(places)), lanes_(places_.size()) {}

    bool arrive(Seconds now, const std::string& plate, Seconds shift_end) {
        update(now);
        if (shift_end <= now || plates_.contains(plate)) return false;
        // The lanes are filled from the front, so the first one with a free place is right.
        for (std::size_t i = 0; i < lanes_.size(); ++i) {
            if (lanes_[i].size() >= places_[i]) continue;
            lanes_[i].insert({shift_end, plate});
            plates_.insert(plate);
            return true;
        }
        return false;
    }

    std::optional<std::string> depart(Seconds now) {
        update(now);
        if (lanes_.empty() || lanes_[0].empty()) return std::nullopt;
        std::string plate = lanes_[0].extract(lanes_[0].begin()).value().plate;
        plates_.erase(plate);
        move_up();
        return plate;
    }

    // The plates in every lane, ordered by the end of the shift
    std::vector<std::vector<std::string>> lanes(Seconds now) {
        update(now);
        std::vector<std::vector<std::string>> result;
        for (const Lane& lane : lanes_) {
            result.emplace_back();
            for (const Taxi& taxi : lane) result.back().push_back(taxi.plate);
        }
        return result;
    }

private:
    struct Taxi {
        Seconds shift_end;
        std::string plate;

        auto operator<=>(const Taxi&) const = default;
    };
    using Lane = std::set<Taxi>;

    // Everything that has happened since the last call
    void update(Seconds now) {
        bool changed = false;
        for (Lane& lane : lanes_)
            while (!lane.empty() && lane.begin()->shift_end <= now) {
                plates_.erase(lane.begin()->plate);
                lane.erase(lane.begin());
                changed = true;
            }
        if (changed) move_up();
    }

    // Fills all free places, from the front lane to the back.
    void move_up() {
        std::size_t source = 0;
        for (std::size_t i = 0; i < lanes_.size(); ++i) {
            while (lanes_[i].size() < places_[i]) {
                if (source <= i) source = i + 1;
                while (source < lanes_.size() && lanes_[source].empty()) ++source;
                if (source >= lanes_.size()) return;
                lanes_[i].insert(lanes_[source].extract(std::prev(lanes_[source].end())));
            }
        }
    }

    const std::vector<std::size_t> places_;
    std::vector<Lane> lanes_;
    std::unordered_set<std::string> plates_;
};
