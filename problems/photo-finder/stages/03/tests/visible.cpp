#include <stdexcept>
#include <string>
#include <string_view>

#include "photo_finder.h"
#include "test.h"

namespace {
bool is_wrong(std::string_view text) {
    try {
        parse_filter(text);
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}
}  // namespace

TEST(SearchWithText) {
    const Photo sea{"sea", 2'000'000, 2021, {"beach", "sun"}};
    const Photo cat{"cat", 300'000, 2021, {"cat", "beach"}};
    const FilterPtr f = parse_filter("tag:beach and not (tag:cat or size:5000000)");
    CHECK(f->matches(sea));
    CHECK(!f->matches(cat));
    CHECK(parse_filter("size:299999 and year:2021 and tag:cat")->matches(cat));
}

TEST(CorrectAndWrong) {
    for (const char* text : {"year:2021 and not tag:cat", "tag:a or tag:b and (tag:c)", "not not tag:a"})
        CHECK(!is_wrong(text));
    for (const char* text : {"tag:a tag:b", "tag:a and", "(tag:a", "year:2021-2019", "size:12kb", ""})
        CHECK(is_wrong(text));
}
