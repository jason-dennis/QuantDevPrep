#include <atomic>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "batch_shipper.h"
#include "recording_transport.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(LimitsAreChecked) {
    RecordingTransport transport;
    bool thrown = false;
    try {
        BatchShipper shipper(transport, 5, 1ms, 4);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
    BatchShipper same(transport, 2, 1h);
    same.submit("a");
    same.submit("b");
    same.flush();
    CHECK_EQ(transport.lines().size(), 2u);
}

TEST(AgeStillCounts) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 100, 50ms, 100);
    std::this_thread::sleep_for(50ms);  // the thread in the background is waiting now
    const auto start = RecordingTransport::Clock::now();
    shipper.submit("a");
    std::this_thread::sleep_for(400ms);
    CHECK_EQ(transport.batches().size(), 1u);
    CHECK(transport.times()[0] - start >= 50ms);
}

TEST(DestructorSendsEverything) {
    RecordingTransport transport(20ms);
    {
        BatchShipper shipper(transport, 3, 1h, 100);
        for (int i = 0; i < 20; ++i) shipper.submit(std::to_string(i));
    }
    CHECK_EQ(transport.lines().size(), 20u);
    CHECK_EQ(transport.lines().back(), std::string("19"));
    for (const auto& batch : transport.batches()) CHECK(batch.size() <= 3);
}

TEST(FlushOfNothing) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 3, 1h, 3);
    shipper.flush();
    CHECK_EQ(transport.started(), 0);
}

TEST(LinesInTheTransportAreStillHeld) {
    RecordingTransport transport(300ms);
    BatchShipper shipper(transport, 2, 1h, 2);
    shipper.submit("a");
    shipper.submit("b");
    while (transport.started() == 0) std::this_thread::yield();
    CHECK(!shipper.try_submit("c"));
    shipper.flush();
    CHECK(shipper.try_submit("d"));
}

TEST(EverybodyWhoWaitsWakesUp) {
    RecordingTransport transport(300ms);
    BatchShipper shipper(transport, 2, 1h, 2);
    shipper.submit("a");
    shipper.submit("b");
    std::thread c([&] { shipper.submit("c"); });
    std::thread d([&] { shipper.submit("d"); });
    std::this_thread::sleep_for(100ms);
    shipper.flush();  // three threads wait for the same batch now
    c.join();
    d.join();
    shipper.flush();
    CHECK_EQ(transport.lines().size(), 4u);
}

TEST(ManyThreadsAndLittleRoom) {
    RecordingTransport transport;
    std::atomic<int> refused{0};
    {
        BatchShipper shipper(transport, 4, 1ms, 5);
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&, t] {
                for (int i = 0; i < 500; ++i) {
                    if (t % 2 == 0) shipper.submit("x");
                    else if (!shipper.try_submit("x")) ++refused;
                    if (i % 100 == 0) shipper.flush();
                }
            });
        for (std::thread& t : threads) t.join();
    }
    CHECK_EQ(transport.lines().size() + static_cast<std::size_t>(refused.load()), 2'000u);
    CHECK(!transport.overlapped());
}
