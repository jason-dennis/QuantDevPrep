#pragma once
#include <algorithm>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace detail {

// Everything that is shared between the threads
class Core {
public:
    using Handler = std::function<void(const std::string&)>;

    int subscribe(const std::string& topic, Handler handler) {
        auto entry = std::make_shared<Entry>();
        entry->handler = std::move(handler);
        const std::scoped_lock lock(mutex_);
        const int id = next_++;
        topics_[topic].push_back(entry);
        entries_[id] = {topic, std::move(entry)};
        return id;
    }

    bool unsubscribe(int id) {
        std::shared_ptr<Entry> entry;
        {
            std::unique_lock lock(mutex_);
            const auto found = entries_.find(id);
            if (found == entries_.end()) return false;
            entry = found->second.second;
            const auto topic = topics_.find(found->second.first);
            std::erase(topic->second, entry);
            if (topic->second.empty()) topics_.erase(topic);
            entries_.erase(found);
            entry->active = false;
            // Our own call can only end after this method, so do not wait for it.
            const auto me = std::this_thread::get_id();
            const auto mine = std::count(entry->running.begin(), entry->running.end(), me);
            finished_.wait(lock, [&] {
                return mine > 0 || entry->running.empty();
            });
        }
        // The handler is destroyed here, without the lock.
        return true;
    }

    int publish(const std::string& topic, const std::string& message) {
        std::vector<std::shared_ptr<Entry>> entries;
        {
            const std::scoped_lock lock(mutex_);
            const auto found = topics_.find(topic);
            if (found == topics_.end()) return 0;
            entries = found->second;
        }
        int count = 0;
        for (const auto& entry : entries) {
            {
                const std::scoped_lock lock(mutex_);
                if (!entry->active) continue;
                entry->running.push_back(std::this_thread::get_id());
            }
            ++count;
            // Also if the handler throws
            const Running running{*this, *entry};
            entry->handler(message);
        }
        return count;
    }

private:
    struct Entry {
        Handler handler;
        bool active = true;
        std::vector<std::thread::id> running;  // the threads that are inside the handler
    };

    struct Running {
        Core& core;
        Entry& entry;
        ~Running() {
            {
                const std::scoped_lock lock(core.mutex_);
                entry.running.erase(std::find(entry.running.begin(), entry.running.end(), std::this_thread::get_id()));
            }
            core.finished_.notify_all();
        }
    };

    std::mutex mutex_;  // never held while a handler runs
    std::condition_variable finished_;
    int next_ = 1;
    std::unordered_map<std::string, std::vector<std::shared_ptr<Entry>>> topics_;
    std::unordered_map<int, std::pair<std::string, std::shared_ptr<Entry>>> entries_;
};

}  // namespace detail

class Bus {
public:
    using Handler = std::function<void(const std::string&)>;

    int subscribe(const std::string& topic, Handler handler) { return core_->subscribe(topic, std::move(handler)); }
    bool unsubscribe(int id) { return core_->unsubscribe(id); }
    int publish(const std::string& topic, const std::string& message) { return core_->publish(topic, message); }

private:
    std::shared_ptr<detail::Core> core_ = std::make_shared<detail::Core>();
};
