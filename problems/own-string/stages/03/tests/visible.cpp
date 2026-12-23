#include <cstdlib>
#include <new>
#include <string_view>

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

TEST(PutTogether) {
    const String path = "/home/ann";
    const String file = path + "/" + "notes" + ".txt";
    CHECK(file == "/home/ann/notes.txt");
    CHECK("/a" < path);
    CHECK_EQ(String::concat({"a", path, "b"}).size(), 11u);
    CHECK_EQ(path.size(), 9u);
}

TEST(OnlyOneAllocation) {
    const String name = "a name that is too long";
    const long before = allocations;
    const String all = String::concat({name, name, name, name, name, "!"});
    const long after = allocations;
    CHECK_EQ(after - before, 1);
    CHECK_EQ(all.size(), 116u);
    const long start = allocations;
    const bool same = String("a") + "b" + "c" + "d" == "abcd";
    const long end = allocations;
    CHECK(same);
    CHECK_EQ(end, start);
}
