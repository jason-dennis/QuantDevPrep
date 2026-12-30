#pragma once
#include <cstdint>
#include <vector>

class Monitor {
public:
    // timeout: how long a client may be silent, in milliseconds
    explicit Monitor(std::int64_t timeout) { (void)timeout; }

    // This client has said something.
    void heard(int client, std::int64_t now) {
        (void)client;
        (void)now;
    }

    // All clients that have been silent for too long. Each one is reported only once.
    std::vector<int> expired(std::int64_t now) {
        (void)now;
        return {};
    }
};
