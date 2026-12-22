#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "batch_shipper.h"
#include "recording_transport.h"
#include "test.h"

using namespace std::chrono_literals;
using Batches = std::vector<std::vector<std::string>>;

TEST(OldLinesAreSent) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 100, 100ms);
    const auto start = RecordingTransport::Clock::now();
    shipper.submit("a");
    shipper.submit("b");
    CHECK(transport.batches().empty());
    std::this_thread::sleep_for(500ms);
    CHECK(transport.batches() == (Batches{{"a", "b"}}));
    CHECK(transport.times()[0] - start >= 100ms);
}

TEST(FullBatchesDoNotWait) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 2, 1h);
    shipper.submit("a");
    shipper.submit("b");
    CHECK_EQ(transport.batches().size(), 1u);
}

TEST(DestructorDoesNotWait) {
    RecordingTransport transport;
    const auto start = RecordingTransport::Clock::now();
    {
        BatchShipper shipper(transport, 100, 1h);
        shipper.submit("a");
    }
    CHECK(transport.batches() == (Batches{{"a"}}));
    CHECK(RecordingTransport::Clock::now() - start < 5s);
}
