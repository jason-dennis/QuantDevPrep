#include <cstddef>
#include <cstdlib>
#include <new>
#include <random>
#include <string>

#include "test.h"
#include "trade_log.h"

// ThreadSanitizer has its own operator new.
#if defined(__SANITIZE_THREAD__)
#define OWN_NEW 0
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define OWN_NEW 0
#endif
#endif
#ifndef OWN_NEW
#define OWN_NEW 1
#endif

namespace {
long allocations = 0;
}

#if OWN_NEW
void* operator new(std::size_t size) {
    ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
#endif

TEST(BadLines) {
    for (const char* line :
         {"", ";", ";;", ";1;1", "A", "A;1", "A;1;1;", "A;;1", "A;1;", "A;0;1", "A;0.0000;1", "A;1;0", "A;1.;1", "A;.5;1",
          "A;1.23456;1", "A;1234567;1", "A;1;1234567", "A;-1;1", "A;+1;1", "A;1;-1", "A; 1;1", "A;1 ;1", "A;1;1 ",
          "A;1;1\r", "A;1.2.3;1", "A;1e3;1", "A;1;1.0", "A;0x1;1"}) {
        const Summary s = summarize(std::string(line) + "\n");
        CHECK_EQ(s.bad_lines, 1u);
        CHECK(s.symbols.empty());
    }
}

TEST(ValidLines) {
    CHECK(summarize("A;000001;000001").symbols.at("A") == (Stats{1, 1, 10'000, 10'000, 10'000}));
    CHECK(summarize(" A ;0.0001;1\n").symbols.at(" A ") == (Stats{1, 1, 1, 1, 1}));
    CHECK(summarize("a b.c;999999.9999;999999").symbols.at("a b.c") ==
          (Stats{1, 999'999, 9'999'999'999LL * 999'999, 9'999'999'999, 9'999'999'999}));
}

TEST(LinesAtTheEnd) {
    CHECK_EQ(summarize("").bad_lines, 0u);
    CHECK_EQ(summarize("\n").bad_lines, 1u);
    CHECK_EQ(summarize("\n\nA;1;1").bad_lines, 2u);
    CHECK_EQ(summarize("A;1;1\n").bad_lines, 0u);
    CHECK_EQ(summarize("A;1;1\n\n").bad_lines, 1u);
}

TEST(OnlyNewSymbolsNeedMemory) {
    std::string text;
    for (int i = 0; i < 50'000; ++i)
        text += "A SYMBOL WITH A VERY LONG NAME " + std::to_string(i % 10) + (i % 5 ? ";12.75;100\n" : ";12.75;1x\n");
    const long before = allocations;
    const Summary s = summarize(text);
    const long after = allocations;
    CHECK(after - before <= 100);
    CHECK_EQ(s.bad_lines, 10'000u);
    CHECK_EQ(s.symbols.size(), 8u);
}
