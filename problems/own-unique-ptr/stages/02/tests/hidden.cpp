#include <string>
#include <utility>

#include "test.h"
#include "unique_ptr.h"

namespace {
struct Logging {
    std::string* log = nullptr;
    char name = '?';
    void operator()(int* p) const {
        *log += name;
        *log += std::to_string(*p);
        delete p;
    }
};
using P = UniquePtr<int, Logging>;
}  // namespace

TEST(ADeleterWithAState) {
    std::string log;
    {
        P a(new int(1), Logging{&log, 'a'});
        P b(new int(2), Logging{&log, 'b'});
        a = std::move(b);
        CHECK_EQ(log, std::string("a1"));  // the old object with the old deleter
        CHECK_EQ(a.get_deleter().name, 'b');
        P c = std::move(a);
        c.reset(new int(3));
        CHECK_EQ(log, std::string("a1b2"));
        c.get_deleter().name = 'x';
        delete c.release();
        c.reset(new int(4));
    }
    CHECK_EQ(log, std::string("a1b2x4"));
}

TEST(AFunctionPointer) {
    static int calls = 0;
    {
        UniquePtr<int, void (*)(int*)> p(new int(1), [](int* q) {
            ++calls;
            delete q;
        });
        UniquePtr<int, void (*)(int*)> q = std::move(p);
        CHECK_EQ(*q, 1);
    }
    CHECK_EQ(calls, 1);
}
