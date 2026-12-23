#include <memory>
#include <string>
#include <utility>

#include "test.h"
#include "unique_ptr.h"

namespace {
int closed = 0;
struct Close {
    void operator()(int* p) const {
        ++closed;
        delete p;
    }
};
}  // namespace

TEST(AnEmptyDeleterIsFree) {
    CHECK_EQ(sizeof(UniquePtr<int, Close>), sizeof(int*));
    CHECK_EQ(sizeof(UniquePtr<int>), sizeof(int*));
    {
        UniquePtr<int, Close> p(new int(1));
        UniquePtr<int, Close> q;
    }
    CHECK_EQ(closed, 1);
}

TEST(MakeOne) {
    const auto p = make_unique_ptr<std::string>(3, 'x');
    CHECK_EQ(*p, std::string("xxx"));
    struct Holder {
        explicit Holder(std::unique_ptr<int> v) : value(std::move(v)) {}
        std::unique_ptr<int> value;
    };
    CHECK_EQ(*make_unique_ptr<Holder>(std::make_unique<int>(4))->value, 4);
}
