#include <algorithm>
#include <array>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "batch_shipper.h"
#include "recording_transport.h"
#include "test.h"

TEST(ZeroLinesIsRefused) {
    RecordingTransport transport;
    bool thrown = false;
    try {
        BatchShipper shipper(transport, 0);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(BatchesOfOne) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 1);
    for (int i = 0; i < 5; ++i) {
        shipper.submit(std::to_string(i));
        CHECK_EQ(transport.batches().size(), static_cast<std::size_t>(i + 1));
    }
}

TEST(NothingToSendInTheDestructor) {
    RecordingTransport transport;
    { BatchShipper shipper(transport, 5); }
    CHECK_EQ(transport.started(), 0);
}

TEST(OrderAndSizeWithSeveralThreads) {
    RecordingTransport transport(std::chrono::milliseconds(1));
    {
        BatchShipper shipper(transport, 10);
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&, t] {
                for (int i = 0; i < 300; ++i) {
                    shipper.submit(std::to_string(t * 1'000 + i));
                    if (i % 97 == 0) shipper.flush();
                }
            });
        for (std::thread& t : threads) t.join();
    }
    CHECK(!transport.overlapped());
    for (const auto& batch : transport.batches()) CHECK(!batch.empty() && batch.size() <= 10);
    // The lines of each single thread have to be in order.
    std::array<int, 4> next{};
    for (const std::string& line : transport.lines()) {
        const int number = std::stoi(line);
        CHECK_EQ(number % 1'000, next[static_cast<std::size_t>(number / 1'000)]++);
    }
    for (const int n : next) CHECK_EQ(n, 300);
}
