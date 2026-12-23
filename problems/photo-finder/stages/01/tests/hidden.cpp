#include <memory>
#include <string>
#include <vector>

#include "photo_finder.h"
#include "test.h"

TEST(BordersOfTheConditions) {
    const Photo photo{"a", 100, 2020, {"Sun"}};
    CHECK(larger_than(99)->matches(photo));
    CHECK(!larger_than(100)->matches(photo));
    CHECK(taken_between(2020, 2020)->matches(photo));
    CHECK(!taken_between(2021, 2019)->matches(photo));
    CHECK(!taken_between(2021, 2030)->matches(photo));
    CHECK(has_tag("Sun")->matches(photo));
    CHECK(!has_tag("sun")->matches(photo));
    CHECK(!has_tag("Su")->matches(photo));
}

TEST(TheFilterOwnsItsText) {
    FilterPtr filter;
    {
        const std::string tag = "a tag that is longer than the small buffer of a string";
        filter = has_tag(tag);
    }
    CHECK(filter->matches({"a", 1, 1, {"a tag that is longer than the small buffer of a string"}}));
}

namespace {
class Counting : public Filter {
public:
    explicit Counting(int& calls) : calls_(calls) {}
    bool matches(const Photo& photo) const override { return ++calls_ % 2 == 0 && photo.bytes > 0; }

private:
    int& calls_;
};
}  // namespace

TEST(AFilterFromOutside) {
    int calls = 0;
    const std::vector<Photo> photos(5, Photo{"x", 1, 1, {}});
    CHECK_EQ(find_photos(photos, Counting(calls)).size(), 2u);
    CHECK_EQ(calls, 5);
}
