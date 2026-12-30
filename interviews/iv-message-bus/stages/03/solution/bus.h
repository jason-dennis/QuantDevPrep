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

// Leaves the bus when it is destroyed. The bus may already be gone then.
class Subscription {
public:
    Subscription() = default;
    ~Subscription() { cancel(); }

    Subscription(Subscription&& other) noexcept : core_(std::move(other.core_)), id_(std::exchange(other.id_, 0)) {}

    Subscription& operator=(Subscription&& other) noexcept {
        if (this != &other) {
            cancel();
            core_ = std::move(other.core_);
            id_ = std::exchange(other.id_, 0);
        }
        return *this;
    }

    void cancel() {
        const int id = std::exchange(id_, 0);
        if (id == 0) return;
        if (const std::shared_ptr<detail::Core> core = std::exchange(core_, {}).lock()) core->unsubscribe(id);
    }

    explicit operator bool() const { return id_ != 0; }

private:
    friend class Bus;
    Subscription(std::weak_ptr<detail::Core> core, int id) : core_(std::move(core)), id_(id) {}

    std::weak_ptr<detail::Core> core_;
    int id_ = 0;
};

class Bus {
public:
    using Handler = std::function<void(const std::string&)>;

    int subscribe(const std::string& topic, Handler handler) { return core_->subscribe(topic, std::move(handler)); }
    bool unsubscribe(int id) { return core_->unsubscribe(id); }
    int publish(const std::string& topic, const std::string& message) { return core_->publish(topic, message); }

    [[nodiscard]] Subscription listen(const std::string& topic, Handler handler) {
        return {core_, core_->subscribe(topic, std::move(handler))};
    }

private:
    std::shared_ptr<detail::Core> core_ = std::make_shared<detail::Core>();
};
