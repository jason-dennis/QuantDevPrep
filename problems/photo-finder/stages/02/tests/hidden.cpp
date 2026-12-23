#include <memory>
#include <string>
#include <utility>

#include "photo_finder.h"
#include "test.h"

namespace {
int alive = 0;

class Spy : public Filter {
public:
    Spy(char name, bool answer, std::string& log) : name_(name), answer_(answer), log_(log) { ++alive; }
    ~Spy() override { --alive; }
    bool matches(const Photo&) const override {
        log_ += name_;
        return answer_;
    }

private:
    char name_;
    bool answer_;
    std::string& log_;
};
}  // namespace

TEST(OnlyAsksWhatIsNecessary) {
    const Photo photo{"x", 1, 1, {}};
    std::string log;
    for (const bool a : {false, true})
        for (const bool b : {false, true}) {
            const auto spy = [&](char name, bool answer) { return std::make_unique<Spy>(name, answer, log); };
            log.clear();
            CHECK_EQ(both(spy('a', a), spy('b', b))->matches(photo), a && b);
            CHECK_EQ(log, std::string(a ? "ab" : "a"));
            log.clear();
            CHECK_EQ(either(spy('a', a), spy('b', b))->matches(photo), a || b);
            CHECK_EQ(log, std::string(a ? "a" : "ab"));
        }
    CHECK_EQ(alive, 0);
}

TEST(DeepCombinations) {
    std::string log;
    FilterPtr filter = std::make_unique<Spy>('x', true, log);
    for (int i = 0; i < 1'001; ++i) filter = negate(std::move(filter));
    CHECK(!filter->matches({"x", 1, 1, {}}));
    CHECK_EQ(alive, 1);
    filter.reset();
    CHECK_EQ(alive, 0);
}
