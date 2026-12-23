#include <optional>
#include <string>

#include "optional.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    Optional<std::string> name;
    CHECK(!name.has_value());
    CHECK_EQ(name.value_or("nobody"), std::string("nobody"));
    name.emplace(3, 'x');
    CHECK_EQ(*name, std::string("xxx"));
    CHECK_EQ(name->size(), 3u);
    name.reset();
    bool thrown = false;
    try {
        name.value();
    } catch (const std::bad_optional_access&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(SimpleNumbers) {
    const Optional<int> x = 5;
    CHECK(static_cast<bool>(x));
    CHECK_EQ(x.value(), 5);
    CHECK_EQ(x.value_or(7), 5);
    CHECK_EQ(sizeof(Optional<double>), 2 * sizeof(double));
}
