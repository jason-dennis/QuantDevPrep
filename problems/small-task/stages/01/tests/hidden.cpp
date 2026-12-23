#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>

#include "small_task.h"
#include "test.h"

namespace {
int allocations = 0;
}

void* operator new(std::size_t size) {
    ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

TEST(NeverAsksForMemory) {
    const int before = allocations;
    long sum = 0;
    {
        std::array<long, 5> data{1, 2, 3, 4, 5};
        Task task([data, &sum] {
            for (const long d : data) sum += d;
        });
        task();
    }
    const int after = allocations;
    CHECK_EQ(after, before);
    CHECK_EQ(sum, 15);
}

TEST(DestroysTheFunction) {
    const auto shared = std::make_shared<int>(1);
    {
        Task task([shared] { ++*shared; });
        CHECK_EQ(shared.use_count(), 2);
        task();
    }
    CHECK_EQ(shared.use_count(), 1);
    CHECK_EQ(*shared, 2);
}

TEST(KeepsItsState) {
    int last = 0;
    Task task([count = 0, &last]() mutable { last = ++count; });
    for (int i = 0; i < 5; ++i) task();
    CHECK_EQ(last, 5);
}

namespace {
int calls = 0;
int free_function() { return ++calls; }

struct alignas(std::max_align_t) Aligned {
    std::uintptr_t* address;
    void operator()() const { *address = reinterpret_cast<std::uintptr_t>(this); }
};
}  // namespace

TEST(FunctionsAndAlignment) {
    Task f(&free_function);
    f();
    CHECK_EQ(calls, 1);
    std::uintptr_t address = 1;
    Task g(Aligned{&address});
    g();
    CHECK_EQ(address % alignof(std::max_align_t), 0u);
}

TEST(ExceptionsGoThrough) {
    Task task([] { throw 42; });
    int caught = 0;
    try {
        task();
    } catch (const int e) {
        caught = e;
    }
    CHECK_EQ(caught, 42);
    CHECK(static_cast<bool>(task));
}
