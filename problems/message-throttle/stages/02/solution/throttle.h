#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using Nanos = std::int64_t;

class Throttle {
public:
    Throttle(std::size_t limit, Nanos window) : limit_(limit), window_(window) {
        if (limit == 0 || window <= 0) throw std::invalid_argument("Throttle");
    }

    bool allow(Nanos now) {
        if (!has_room(now)) return false;
        record(now);
        return true;
    }

    // The two halves of allow, for callers that have to ask several throttles.
    bool has_room(Nanos now) const {
        // The message that was sent limit_ messages ago has to be out of the window.
        return sent_.size() < limit_ || sent_[oldest_] <= now - window_;
    }

    void record(Nanos now) {
        if (sent_.size() < limit_) {
            sent_.push_back(now);
            return;
        }
        sent_[oldest_] = now;
        oldest_ = (oldest_ + 1) % limit_;
    }

private:
    std::size_t limit_;
    Nanos window_;
    std::vector<Nanos> sent_;  // a ring with the times of the last limit_ messages
    std::size_t oldest_ = 0;
};

using ClientId = std::uint32_t;

struct Limit {
    std::size_t count;
    Nanos window;
};

class SessionThrottle {
public:
    SessionThrottle(Limit session, Limit per_client)
        : session_(session.count, session.window), per_client_(per_client) {
        Throttle(per_client.count, per_client.window);  // checks the values now
    }

    bool allow(ClientId client, Nanos now) {
        Throttle& own = throttle_of(client);
        // Ask both before recording anything. A rejected message must not use up
        // a place anywhere.
        if (!session_.has_room(now) || !own.has_room(now)) return false;
        session_.record(now);
        own.record(now);
        return true;
    }

private:
    Throttle& throttle_of(ClientId client) {
        return clients_.try_emplace(client, per_client_.count, per_client_.window).first->second;
    }

    Throttle session_;
    Limit per_client_;
    std::unordered_map<ClientId, Throttle> clients_;
};
