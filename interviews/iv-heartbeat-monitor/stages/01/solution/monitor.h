#pragma once
#include <cstdint>
#include <iterator>
#include <list>
#include <unordered_map>
#include <vector>

// All clients have the same timeout, so the one that was silent the longest is always
// at the front of the list.
class Monitor {
public:
    explicit Monitor(std::int64_t timeout) : timeout_(timeout) {}

    void heard(int client, std::int64_t now) {
        const auto found = places_.find(client);
        if (found != places_.end()) {
            found->second->time = now;
            clients_.splice(clients_.end(), clients_, found->second);
            return;
        }
        clients_.push_back({client, now});
        places_[client] = std::prev(clients_.end());
    }

    std::vector<int> expired(std::int64_t now) {
        std::vector<int> result;
        while (!clients_.empty() && now - clients_.front().time > timeout_) {
            result.push_back(clients_.front().id);
            places_.erase(clients_.front().id);
            clients_.pop_front();
        }
        return result;
    }

private:
    struct Client {
        int id;
        std::int64_t time;
    };

    std::int64_t timeout_;
    std::list<Client> clients_;  // whoever was silent the longest is first
    std::unordered_map<int, std::list<Client>::iterator> places_;
};
