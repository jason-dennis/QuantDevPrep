#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "batch_shipper.h"
#include "recording_transport.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(TheClockStartsAgainForEveryBatch) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 2, 400ms);
    shipper.submit("a");
    std::this_thread::sleep_for(200ms);
    shipper.submit("b");  // full
    CHECK_EQ(transport.batches().size(), 1u);
    const auto start = RecordingTransport::Clock::now();
    shipper.submit("c");
    std::this_thread::sleep_for(1'200ms);
    CHECK_EQ(transport.batches().size(), 2u);
    CHECK(transport.times()[1] - start >= 400ms);
}

TEST(SeveralBatchesByTime) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 100, 50ms);
    for (int i = 0; i < 3; ++i) {
        shipper.submit(std::to_string(i));
        std::this_thread::sleep_for(400ms);
        CHECK_EQ(transport.batches().size(), static_cast<std::size_t>(i + 1));
    }
}

TEST(FlushedLinesAreNotSentAgain) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 100, 50ms);
    shipper.submit("a");
    shipper.flush();
    std::this_thread::sleep_for(300ms);
    CHECK_EQ(transport.started(), 1);
}

TEST(NoLineGetsTooOld) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 1'000'000, 50ms);
    // New lines all the time must not move the deadline.
    const auto start = RecordingTransport::Clock::now();
    while (RecordingTransport::Clock::now() - start < 1s) {
        shipper.submit("x");
        std::this_thread::sleep_for(5ms);
    }
    CHECK(transport.batches().size() >= 4u);
}

TEST(TimeAndSizeTogether) {
    RecordingTransport transport;
    {
        BatchShipper shipper(transport, 5, 1ms);
        std::vector<std::thread> threads;
        for (int t = 0; t < 3; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 500; ++i) {
                    shipper.submit("x");
                    if (i % 50 == 0) std::this_thread::sleep_for(2ms);
                }
            });
        for (std::thread& t : threads) t.join();
    }
    CHECK_EQ(transport.lines().size(), 1'500u);
    CHECK(!transport.overlapped());
}

TEST(ManyShippersComeAndGo) {
    RecordingTransport transport;
    for (int i = 0; i < 200; ++i) {
        BatchShipper shipper(transport, 10, 1ms);
        if (i % 2 == 0) shipper.submit("x");
    }
    CHECK_EQ(transport.lines().size(), 100u);
}
