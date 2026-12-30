#pragma once
#include <cstdint>
#include <optional>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

// The clients are sorted by the moment at which they expire.
class Monitor {
public:
    explicit Monitor(std::int64_t timeout) : timeout_(timeout) {}

    void heard(int client, std::int64_t now) {
        auto [found, is_new] = clients_.try_emplace(client, State{now, timeout_});
        State& state = found->second;
        if (is_new) {
            deadlines_.emplace(now + state.timeout, client);
            return;
        }
        const std::int64_t old = state.last + state.timeout;
        state.last = now;
        move(client, old, now + state.timeout);
    }

    bool set_timeout(int client, std::int64_t timeout) {
        const auto found = clients_.find(client);
        if (found == clients_.end()) return false;
        State& state = found->second;
        const std::int64_t old = state.last + state.timeout;
        state.timeout = timeout;
        move(client, old, state.last + timeout);
        return true;
    }

    bool remove(int client) {
        const auto found = clients_.find(client);
        if (found == clients_.end()) return false;
        deadlines_.erase({found->second.last + found->second.timeout, client});
        clients_.erase(found);
        return true;
    }

    std::optional<std::int64_t> next_deadline() const {
        if (deadlines_.empty()) return std::nullopt;
        return deadlines_.begin()->first;
    }

    std::vector<int> expired(std::int64_t now) {
        std::vector<int> result;
        while (!deadlines_.empty() && deadlines_.begin()->first < now) {
            result.push_back(deadlines_.begin()->second);
            clients_.erase(deadlines_.begin()->second);
            deadlines_.erase(deadlines_.begin());
        }
        return result;
    }

private:
    struct State {
        std::int64_t last;
        std::int64_t timeout;
    };

    void move(int client, std::int64_t from, std::int64_t to) {
        // The node changes its place, but it stays the same memory.
        auto node = deadlines_.extract({from, client});
        node.value().first = to;
        deadlines_.insert(std::move(node));
    }

    std::int64_t timeout_;
    std::unordered_map<int, State> clients_;
    std::set<std::pair<std::int64_t, int>> deadlines_;  // the time and the client
};
