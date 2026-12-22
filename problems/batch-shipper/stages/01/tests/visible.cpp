#include <string>
#include <thread>
#include <vector>

#include "batch_shipper.h"
#include "recording_transport.h"
#include "test.h"

using Batches = std::vector<std::vector<std::string>>;

TEST(SendWhenFull) {
    RecordingTransport transport;
    BatchShipper shipper(transport, 3);
    shipper.submit("a");
    shipper.submit("b");
    CHECK(transport.batches().empty());
    shipper.submit("c");
    CHECK(transport.batches() == (Batches{{"a", "b", "c"}}));
    shipper.submit("d");
    CHECK_EQ(transport.batches().size(), 1u);
}

TEST(FlushAndDestructor) {
    RecordingTransport transport;
    {
        BatchShipper shipper(transport, 10);
        shipper.flush();
        shipper.submit("a");
        shipper.flush();
        shipper.flush();
        shipper.submit("b");
    }
    CHECK(transport.batches() == (Batches{{"a"}, {"b"}}));
}

TEST(SeveralThreads) {
    RecordingTransport transport;
    {
        BatchShipper shipper(transport, 7);
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&, t] {
                for (int i = 0; i < 1'000; ++i) shipper.submit(std::to_string(t * 1'000 + i));
            });
        for (std::thread& t : threads) t.join();
    }
    CHECK_EQ(transport.lines().size(), 4'000u);
    CHECK(!transport.overlapped());
}
