#include <atomic>
#include <chrono>
#include <thread>
#include <utility>
#include <vector>

#include "museum_room.h"
#include "test.h"

using namespace std::chrono_literals;

namespace {
// Joins in its destructor, like std::jthread, which is not in every standard library yet.
class Thread {
public:
    template <class Function>
    explicit Thread(Function function) : thread_(std::move(function)) {}
    Thread(Thread&&) noexcept = default;
    ~Thread() {
        if (thread_.joinable()) thread_.join();
    }
    void join() { thread_.join(); }

private:
    std::thread thread_;
};
}  // namespace

TEST(VisitorsAreInsideTogether) {
    MuseumRoom room;
    std::atomic<int> inside = 0;
    std::vector<Thread> visitors;
    for (int i = 0; i < 4; ++i)
        visitors.emplace_back([&] {
            room.enter_visitor();
            ++inside;
            // Everybody waits for the others. This only ends if all are inside together.
            while (inside < 4) std::this_thread::sleep_for(1ms);
            room.leave_visitor();
        });
}

TEST(ACleanerWaitsForTheVisitors) {
    MuseumRoom room;
    std::atomic<bool> cleaning = false;
    room.enter_visitor();
    room.enter_visitor();
    Thread cleaner([&] {
        room.enter_cleaner();
        cleaning = true;
        room.leave_cleaner();
    });
    std::this_thread::sleep_for(30ms);
    CHECK(!cleaning);
    room.leave_visitor();
    std::this_thread::sleep_for(30ms);
    CHECK(!cleaning);
    room.leave_visitor();
    cleaner.join();
    CHECK(cleaning.load());
}
