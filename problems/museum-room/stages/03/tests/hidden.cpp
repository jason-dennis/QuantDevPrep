#include <atomic>
#include <chrono>
#include <random>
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

TEST(AVisitorWhoGaveUpIsNotCounted) {
    MuseumRoom room;
    room.enter_cleaner();
    CHECK(!room.enter_visitor_for(5ms));
    CHECK(!room.enter_visitor_for(5ms));
    room.leave_cleaner();
    // If somebody was counted, the room would never be empty again.
    CHECK(room.enter_cleaner_for(1s));
    room.leave_cleaner();
}

TEST(TheOtherCleanerStillCounts) {
    MuseumRoom room;
    room.enter_visitor();
    std::atomic<bool> visitor_in = false, cleaner_in = false;
    Thread patient([&] {
        room.enter_cleaner();
        cleaner_in = true;
        room.leave_cleaner();
    });
    Thread impatient([&] { room.enter_cleaner_for(60ms); });
    std::this_thread::sleep_for(30ms);
    Thread visitor([&] {
        room.enter_visitor();
        visitor_in = true;
        room.leave_visitor();
    });
    impatient.join();
    std::this_thread::sleep_for(30ms);
    CHECK(!visitor_in);
    CHECK(!cleaner_in);
    room.leave_visitor();
    visitor.join();
    patient.join();
    CHECK(cleaner_in.load());
}

TEST(NoWakeUpIsLost) {
    MuseumRoom room;
    std::atomic<int> mistakes = 0;
    long data[2] = {0, 0};
    std::atomic<long> cleaned = 0;
    std::vector<Thread> threads;
    for (unsigned t = 0; t < 6; ++t)
        threads.emplace_back([&, t] {
            std::mt19937 random(t);
            for (int i = 0; i < 1'200; ++i) {
                const auto patience = std::chrono::microseconds(random() % 60);
                // Some have no limit. They would wait forever after a lost wake-up.
                const bool forever = random() % 3 == 0;
                if (t % 2) {
                    if (forever) room.enter_cleaner();
                    else if (!room.enter_cleaner_for(patience)) continue;
                    ++data[0];
                    if (i % 16 == 0) std::this_thread::sleep_for(20us);
                    ++data[1];
                    ++cleaned;
                    room.leave_cleaner();
                } else {
                    if (forever) room.enter_visitor();
                    else if (!room.enter_visitor_for(patience)) continue;
                    if (data[0] != data[1]) ++mistakes;
                    if (i % 16 == 0) std::this_thread::sleep_for(20us);
                    room.leave_visitor();
                }
            }
        });
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
    CHECK_EQ(data[0], cleaned.load());
    CHECK(room.enter_cleaner_for(0ns));
    room.leave_cleaner();
}
