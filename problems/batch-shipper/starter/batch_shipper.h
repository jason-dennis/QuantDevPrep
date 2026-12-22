#pragma once
#include <cstddef>
#include <string>

#include "transport.h"

class BatchShipper {
public:
    // transport: the connection to the server. It lives longer than the shipper.
    // max_lines: the largest number of lines in one batch
    BatchShipper(Transport& transport, std::size_t max_lines) {
        (void)transport;
        (void)max_lines;
    }

    BatchShipper(const BatchShipper&) = delete;
    BatchShipper& operator=(const BatchShipper&) = delete;

    // Adds one line. Several threads can call this at the same time.
    void submit(std::string line) { (void)line; }

    // Sends all lines that are still waiting.
    void flush() {}
};
