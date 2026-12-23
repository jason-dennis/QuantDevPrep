#include <random>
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

// Creates a random search and calculates its result at the same time. Tag "t" exists, "f" does not.
std::string random_search(std::mt19937& random, int depth, int level, bool& value) {
    const auto spaces = [&] { return std::string(1 + random() % 2, ' '); };
    if (level < 2 && depth > 0) {
        std::string text = random_search(random, depth - 1, level + 1, value);
        for (auto n = random() % 3; n > 0; --n) {
            bool other = false;
            text += spaces() + (level == 0 ? "or" : "and") + spaces() + random_search(random, depth - 1, level + 1, other);
            value = level == 0 ? value || other : value && other;
        }
        return text;
    }
    if (depth > 0 && random() % 3 == 0) {
        const std::string text = "not" + spaces() + random_search(random, depth - 1, 2, value);
        value = !value;
        return text;
    }
    if (depth > 0) return "(" + random_search(random, depth - 1, 0, value) + ")";
    value = random() % 2;
    return value ? "tag:t" : "tag:f";
}
}  // namespace

TEST(CompareWithRandomSearches) {
    std::mt19937 random(9);
    const Photo photo{"x", 1, 1, {"t"}};
    for (int i = 0; i < 3'000; ++i) {
        bool expected = false;
        const std::string text = random_search(random, 7, 0, expected);
        CHECK_EQ(parse_filter(text)->matches(photo), expected);
    }
}

TEST(MoreWrongSearches) {
    for (const char* text :
         {" ", "()", ")", "tag:a)", "not", "and tag:a", "tag:a or or tag:b", "tag:", "tag", "color:red", ":a", "size:",
          "size:-5", "size:+5", "size:99999999999999999999", "year:", "year:-2020", "year:2020-", "year:2020-2021-2022",
          "year:99999999999", "tag:a AND tag:b", "tag:a (tag:b)", "not (", "tag:a\tand tag:b\t or tag:c", "Tag:a"})
        CHECK(is_wrong(text));
}

TEST(NamesAndSpaces) {
    const Photo photo{"x", 11, 2020, {"and", "a:b", "Sun-Set", "not"}};
    CHECK(parse_filter("tag:and and tag:not")->matches(photo));
    CHECK(parse_filter("tag:a:b")->matches(photo));
    CHECK(parse_filter("  ( tag:Sun-Set )  ")->matches(photo));
    CHECK(parse_filter("not(tag:x)and(size:10)")->matches(photo));
    CHECK(!parse_filter("size:11")->matches(photo));
    CHECK(parse_filter("year:2020-2020")->matches(photo));
}

TEST(TheFilterDoesNotNeedTheText) {
    FilterPtr filter;
    {
        const std::string text = "tag:" + std::string(100, 'x');
        filter = parse_filter(text);
    }
    CHECK(filter->matches({"x", 1, 1, {std::string(100, 'x')}}));
}
