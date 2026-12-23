#include <atomic>
#include <chrono>
#include <thread>
#include <utility>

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

TEST(GivingUp) {
    MuseumRoom room;
    CHECK(room.enter_visitor_for(0ns));
    CHECK(!room.enter_cleaner_for(0ns));
    CHECK(!room.enter_cleaner_for(10ms));
    CHECK(room.enter_visitor_for(0ns));
    room.leave_visitor();
    room.leave_visitor();
    CHECK(room.enter_cleaner_for(-5ns));
    CHECK(!room.enter_visitor_for(10ms));
    CHECK(!room.enter_cleaner_for(10ms));
    room.leave_cleaner();
    CHECK(room.enter_cleaner_for(std::chrono::nanoseconds::max()));
    room.leave_cleaner();
}

TEST(VisitorsEnterWhenTheCleanerGivesUp) {
    MuseumRoom room;
    room.enter_visitor();
    std::atomic<bool> gave_up = false;
    Thread cleaner([&] { gave_up = !room.enter_cleaner_for(100ms); });
    std::this_thread::sleep_for(40ms);
    Thread visitor([&] {
        room.enter_visitor();
        room.leave_visitor();
    });
    visitor.join();  // while the first visitor is still inside
    CHECK(gave_up.load());
    room.leave_visitor();
}
