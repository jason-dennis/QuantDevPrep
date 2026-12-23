#include <cstdlib>
#include <new>
#include <string_view>
#include <utility>

#include "own_string.h"
#include "test.h"

namespace {
long allocations = 0;
}

void* operator new(std::size_t size) {
    ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) { return operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

TEST(ShortTextsNeedNoMemory) {
    const long before = allocations;
    bool right = true;
    {
        String a = "123456789012345";
        String b = a;
        String c = std::move(a);
        a = b;
        b = std::move(c);
        c += "MSFT";
        c += "";
        right = std::string_view(b) == "123456789012345" && std::string_view(c) == "MSFT";
    }
    const long after = allocations;
    CHECK(right);
    CHECK_EQ(after, before);
}

TEST(SizeAndCapacity) {
    CHECK(sizeof(String) <= 40);
    CHECK_EQ(String::kInside, 15u);
    String s;
    CHECK_EQ(s.capacity(), 15u);
    s = "1234567890123456";
    CHECK(s.capacity() >= 16);
    const char* address = s.c_str();
    const String t = std::move(s);
    CHECK(t.c_str() == address);
    CHECK_EQ(s.capacity(), 15u);
    CHECK(s.empty());
}
