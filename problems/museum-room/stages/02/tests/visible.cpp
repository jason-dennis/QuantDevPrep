#include <atomic>
#include <chrono>
#include <string>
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

TEST(TheExampleStepByStep) {
    MuseumRoom room;
    std::atomic<bool> b_in = false, c1_in = false, c2_in = false, d_in = false;
    std::atomic<bool> b_out = false, c1_out = false, c2_out = false;
    const auto wait_for = [](std::atomic<bool>& flag) {
        while (!flag) std::this_thread::sleep_for(1ms);
    };
    const auto pause = [] { std::this_thread::sleep_for(40ms); };

    room.enter_visitor();  // A
    Thread c1([&] { room.enter_cleaner(); c1_in = true; wait_for(c1_out); room.leave_cleaner(); });
    pause();
    Thread b([&] { room.enter_visitor(); b_in = true; wait_for(b_out); room.leave_visitor(); });
    pause();
    CHECK(!b_in);
    CHECK(!c1_in);
    Thread c2([&] { room.enter_cleaner(); c2_in = true; wait_for(c2_out); room.leave_cleaner(); });
    // The two cleaners have no order, so either of them can be the first one.
    pause();
    room.leave_visitor();
    pause();
    CHECK(c1_in != c2_in);
    CHECK(!b_in);
    (c1_in ? c1_out : c2_out) = true;
    pause();
    CHECK(b_in.load());
    CHECK(c1_in != c2_in);
    Thread d([&] { room.enter_visitor(); d_in = true; room.leave_visitor(); });
    pause();
    CHECK(!d_in);
    b_out = true;
    pause();
    CHECK(c1_in && c2_in && !d_in);
    c1_out = c2_out = true;
    d.join();
    CHECK(d_in.load());
}
