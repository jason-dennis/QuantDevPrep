#include <string>
#include <variant>

#include "test.h"
#include "variant.h"

TEST(ExampleFromTheDescription) {
    Variant<int, std::string> v;
    CHECK_EQ(v.index(), 0u);
    CHECK_EQ(get<int>(v), 0);
    CHECK_EQ(v.emplace<std::string>("hi"), std::string("hi"));
    CHECK(holds<std::string>(v));
    CHECK(!holds<int>(v));
    CHECK(get_if<int>(v) == nullptr);
    CHECK_EQ(*get_if<std::string>(v), std::string("hi"));
    bool thrown = false;
    try {
        get<int>(v);
    } catch (const std::bad_variant_access&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(StoreAValue) {
    const Variant<int, double, std::string> v(2.5);
    CHECK_EQ(v.index(), 1u);
    CHECK_EQ(get<double>(v), 2.5);
}
