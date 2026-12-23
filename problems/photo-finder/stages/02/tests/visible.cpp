#include <string>
#include <vector>

#include "photo_finder.h"
#include "test.h"

using Names = std::vector<std::string>;

TEST(CombinationsOfTheExample) {
    const std::vector<Photo> photos{{"sea.jpg", 2'000'000, 2021, {"beach", "sun"}},
                                    {"cat.jpg", 300'000, 2021, {"cat"}},
                                    {"town.jpg", 1'000'000, 2019, {}}};
    const FilterPtr f = both(taken_between(2021, 2021), negate(has_tag("cat")));
    CHECK(find_photos(photos, *f) == Names{"sea.jpg"});
    const FilterPtr g = either(has_tag("cat"), negate(larger_than(1'000'000)));
    CHECK(find_photos(photos, *g) == (Names{"cat.jpg", "town.jpg"}));
}
