#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class Bus {
public:
    using Handler = std::function<void(const std::string&)>;

    int subscribe(const std::string& topic, Handler handler) {
        const int id = next_++;
        auto entry = std::make_shared<Entry>(Entry{std::move(handler)});
        topics_[topic].push_back(entry);
        entries_[id] = {topic, std::move(entry)};
        return id;
    }

    bool unsubscribe(int id) {
        const auto found = entries_.find(id);
        if (found == entries_.end()) return false;
        auto& [topic, entry] = found->second;
        entry->active = false;  // also for a publish that is running now
        std::erase(topics_[topic], entry);
        if (topics_[topic].empty()) topics_.erase(topic);
        entries_.erase(found);
        return true;
    }

    int publish(const std::string& topic, const std::string& message) {
        const auto found = topics_.find(topic);
        if (found == topics_.end()) return 0;
        // A copy, because the handlers may change the list.
        const std::vector<std::shared_ptr<Entry>> entries = found->second;
        int count = 0;
        for (const auto& entry : entries) {
            if (!entry->active) continue;
            ++count;
            entry->handler(message);
        }
        return count;
    }

private:
    struct Entry {
        Handler handler;
        bool active = true;
    };

    int next_ = 1;
    std::unordered_map<std::string, std::vector<std::shared_ptr<Entry>>> topics_;
    std::unordered_map<int, std::pair<std::string, std::shared_ptr<Entry>>> entries_;
};
