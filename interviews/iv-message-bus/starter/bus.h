#pragma once
#include <functional>
#include <string>

class Bus {
public:
    using Handler = std::function<void(const std::string&)>;

    // Returns a new id. No id is used twice.
    int subscribe(const std::string& topic, Handler handler) {
        (void)topic;
        (void)handler;
        return 0;
    }

    // false if there is no such id
    bool unsubscribe(int id) {
        (void)id;
        return false;
    }

    // Returns how many handlers were called.
    int publish(const std::string& topic, const std::string& message) {
        (void)topic;
        (void)message;
        return 0;
    }
};
