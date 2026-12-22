#include <chrono>
#include <string>
#include <vector>

#include "batch_shipper.h"
#include "recording_transport.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(SubmitDoesNotWaitForTheNetwork) {
    RecordingTransport transport(500ms);
    BatchShipper shipper(transport, 2, 1h, 100);
    const auto start = RecordingTransport::Clock::now();
    for (int i = 0; i < 6; ++i) shipper.submit(std::to_string(i));
    CHECK(RecordingTransport::Clock::now() - start < 400ms);
    shipper.flush();
    CHECK_EQ(transport.batches().size(), 3u);
    CHECK_EQ(transport.lines().back(), std::string("5"));
}

TEST(NoRoom) {
    RecordingTransport transport(300ms);
    BatchShipper shipper(transport, 2, 1h, 3);
    CHECK(shipper.try_submit("a"));
    CHECK(shipper.try_submit("b"));
    CHECK(shipper.try_submit("c"));
    CHECK(!shipper.try_submit("d"));
    shipper.submit("e");  // waits for the first batch
    CHECK_EQ(transport.batches().size(), 1u);
    shipper.flush();
    CHECK(transport.lines() == (std::vector<std::string>{"a", "b", "c", "e"}));
}

TEST(LostBatches) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 2, 1h, 10);
    transport.fail_next(1);
    shipper.submit("a");
    shipper.submit("b");
    shipper.flush();
    CHECK_EQ(shipper.lost(), 2u);
    shipper.submit("c");
    shipper.flush();
    CHECK(transport.lines() == (std::vector<std::string>{"c"}));
    CHECK_EQ(shipper.lost(), 2u);
}
