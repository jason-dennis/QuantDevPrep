// QuantDevPrep benchmark header. One BENCH per bench.cpp:
//
//   BENCH("1,000,000 operations: 60% add, 40% cancel") {
//       OrderBook book;                       // setup is not timed
//       bench.run(1'000'000, [&](std::size_t i) {
//           qdp::keep(book.add(orders[i]));   // one operation
//       });
//   }
//
// Clocks are too coarse to time one fast operation (about 42 ns per tick on
// Apple silicon), so operations are timed in batches. p50 and p99 are taken
// over the average time per operation in each batch. The batch size is fixed,
// so runs stay comparable; change it with bench.run(operations, batch, fn).
#pragma once
#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include "qdp/report.h"

namespace qdp {

// Stops the compiler from removing work whose result is not used.
template <class T>
inline void keep(const T& value) {
    asm volatile("" : : "r"(&value) : "memory");
}

class Bench {
public:
    template <class Operation>
    void run(std::size_t operations, Operation&& operation) {
        run(operations, 32, operation);
    }

    template <class Operation>
    void run(std::size_t operations, std::size_t batch, Operation&& operation) {
        using Clock = std::chrono::steady_clock;
        if (operations == 0) return;
        batch_ = std::max<std::size_t>(1, std::min(batch, operations));
        operations_ = operations;
        samples_.clear();
        samples_.reserve(operations / batch_ + 1);

        const auto start = Clock::now();
        auto previous = start;
        for (std::size_t i = 0; i < operations;) {
            const std::size_t end = std::min(operations, i + batch_);
            const auto count = static_cast<double>(end - i);
            for (; i < end; ++i) operation(i);
            const auto now = Clock::now();
            samples_.push_back(nanoseconds(now - previous) / count);
            previous = now;
        }
        total_ns_ = nanoseconds(previous - start);
        std::sort(samples_.begin(), samples_.end());
    }

    bool has_result() const { return !samples_.empty(); }
    std::string to_json(const char* description) const {
        return "{\"type\":\"bench\",\"description\":" +
               detail::json(description) +
               ",\"operations\":" + std::to_string(operations_) +
               ",\"batch\":" + std::to_string(batch_) +
               ",\"p50Ns\":" + std::to_string(percentile(0.50)) +
               ",\"p99Ns\":" + std::to_string(percentile(0.99)) +
               ",\"opsPerSecond\":" +
               std::to_string(static_cast<double>(operations_) * 1e9 /
                              std::max(total_ns_, 1.0)) +
               "}";
    }

private:
    template <class Duration>
    static double nanoseconds(Duration d) {
        return std::chrono::duration<double, std::nano>(d).count();
    }
    double percentile(double p) const {
        return samples_[static_cast<std::size_t>(
            p * static_cast<double>(samples_.size() - 1))];
    }

    std::vector<double> samples_;
    std::size_t operations_ = 0;
    std::size_t batch_ = 1;
    double total_ns_ = 0;
};

}  // namespace qdp

extern const char* const qdp_bench_description;
void qdp_bench_body(::qdp::Bench& bench);

#define BENCH(description)                                  \
    const char* const qdp_bench_description = description;  \
    void qdp_bench_body([[maybe_unused]] ::qdp::Bench& bench)
