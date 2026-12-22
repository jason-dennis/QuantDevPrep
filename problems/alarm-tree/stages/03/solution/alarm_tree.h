#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <utility>
#include <vector>

struct Points {
    std::int64_t alarm;
    std::int64_t sibling;
    std::int64_t ancestor;
};

struct LevelWindow {
    int first_level;
    std::int64_t points;

    bool operator==(const LevelWindow&) const = default;
};

class AlarmTree {
public:
    // parents[i] is the parent of node i. Node 0 is the root, with parent -1.
    explicit AlarmTree(std::vector<int> parents) : nodes_(parents.size()) {
        for (std::size_t i = 0; i < parents.size(); ++i) {
            nodes_[i].parent = parents[i];
            if (parents[i] < 0) continue;
            Node& parent = at(parents[i]);
            parent.children.push_back(static_cast<int>(i));
            nodes_[i].level = parent.level + 1;
            levels_ = std::max(levels_, nodes_[i].level + 1);
        }
    }

    bool raise(int node) { return set_alarm(node, true); }

    bool clear(int node) { return set_alarm(node, false); }

    std::vector<int> shown() const {
        std::vector<int> result;
        if (nodes_.empty() || !at(0).active()) return result;
        std::vector<int> open{0};  // our own stack, because the tree can be deep
        while (!open.empty()) {
            const int id = open.back();
            open.pop_back();
            result.push_back(id);
            const Node& node = at(id);
            if (node.children_with_alarm > 0)
                open.insert(open.end(), node.children.rbegin(), node.children.rend());
            else
                open.insert(open.end(), node.active_children.rbegin(), node.active_children.rend());
        }
        return result;
    }

    LevelWindow best_levels(int count, int node, const Points& points) const {
        count = std::min(count, levels_);
        std::vector<std::int64_t> sums(static_cast<std::size_t>(levels_) + 1, 0);
        for (const int id : shown()) {
            const Node& n = at(id);
            sums[static_cast<std::size_t>(n.level) + 1] += n.alarm                      ? points.alarm
                                                           : has_sibling_with_alarm(n) ? points.sibling
                                                                                       : points.ancestor;
        }
        for (std::size_t i = 1; i < sums.size(); ++i) sums[i] += sums[i - 1];

        const int level = at(node).level;
        const int from = std::max(0, level - count + 1);
        const int to = std::min(level, levels_ - count);
        const auto sum = [&](int first) {
            return sums[static_cast<std::size_t>(first + count)] - sums[static_cast<std::size_t>(first)];
        };
        LevelWindow best{from, sum(from)};
        for (int first = from + 1; first <= to; ++first)
            if (sum(first) > best.points) best = {first, sum(first)};
        return best;
    }

private:
    struct Node {
        int parent = -1;
        int level = 0;
        bool alarm = false;
        int children_with_alarm = 0;
        std::vector<int> children;
        std::set<int> active_children;

        // There is an alarm here or somewhere below.
        bool active() const { return alarm || !active_children.empty(); }
    };

    Node& at(int id) { return nodes_[static_cast<std::size_t>(id)]; }
    const Node& at(int id) const { return nodes_[static_cast<std::size_t>(id)]; }

    bool has_sibling_with_alarm(const Node& n) const {
        return n.parent >= 0 && at(n.parent).children_with_alarm > 0;
    }

    bool set_alarm(int id, bool alarm) {
        Node& node = at(id);
        if (node.alarm == alarm) return false;
        bool was_active = node.active();
        node.alarm = alarm;
        if (node.parent >= 0) at(node.parent).children_with_alarm += alarm ? 1 : -1;

        // Go up only as long as something changes for the parent.
        while (at(id).active() != was_active && at(id).parent >= 0) {
            const int parent = at(id).parent;
            const bool parent_was_active = at(parent).active();
            if (was_active)
                at(parent).active_children.erase(id);
            else
                at(parent).active_children.insert(id);
            was_active = parent_was_active;
            id = parent;
        }
        return true;
    }

    std::vector<Node> nodes_;
    int levels_ = 1;
};
