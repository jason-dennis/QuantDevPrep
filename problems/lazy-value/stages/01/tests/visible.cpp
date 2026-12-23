#include <string>

#include "lazy_value.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    int calls = 0;
    auto create = [&] {
        ++calls;
        return std::string("table");
    };
    LazyValue<std::string, decltype(create)> table(create);
    CHECK_EQ(calls, 0);
    CHECK(!table.is_created());
    CHECK_EQ(table.get(), std::string("table"));
    table.get() += "!";
    CHECK_EQ(table.get(), std::string("table!"));
    CHECK_EQ(calls, 1);
    CHECK(table.is_created());
}
