#include <string>
#include <vector>

#include "photo_finder.h"
#include "test.h"

using Names = std::vector<std::string>;

TEST(ExampleFromTheDescription) {
    const std::vector<Photo> photos{{"sea.jpg", 2'000'000, 2021, {"beach", "sun"}},
                                    {"cat.jpg", 300'000, 2021, {"cat"}},
                                    {"town.jpg", 1'000'000, 2019, {}}};
    CHECK(find_photos(photos, *larger_than(1'000'000)) == Names{"sea.jpg"});
    CHECK(find_photos(photos, *taken_between(2020, 2021)) == (Names{"sea.jpg", "cat.jpg"}));
    CHECK(find_photos(photos, *has_tag("cat")) == Names{"cat.jpg"});
    CHECK(find_photos({}, *has_tag("cat")).empty());
}
