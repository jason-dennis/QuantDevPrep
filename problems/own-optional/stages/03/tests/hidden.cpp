#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "optional.h"
#include "test.h"

TEST(OnlyMovable) {
    Optional<std::unique_ptr<int>> box(std::make_unique<int>(5));
    const auto result = std::move(box)
                            .transform([](std::unique_ptr<int> p) {
                                ++*p;
                                return p;
                            })
                            .or_else([] { return Optional<std::unique_ptr<int>>(); })
                            .and_then([](std::unique_ptr<int>&& p) { return Optional<int>(*p * 10); });
    CHECK_EQ(*result, 60);
}

namespace {
int copies = 0;
struct Copies {
    Copies() = default;
    Copies(const Copies&) { ++copies; }
    Copies(Copies&&) noexcept {}
    Copies& operator=(const Copies&) = default;
};
}  // namespace

TEST(NoUnnecessaryCopies) {
    Optional<Copies> box;
    box.emplace();
    CHECK_EQ(box.transform([](const Copies&) { return 1; }).value(), 1);
    CHECK((box.and_then([](const auto& c) { return Optional<bool>(std::is_same_v<decltype(c), const Copies&>); }).value()));
    std::move(box).or_else([] { return Optional<Copies>(); });
    CHECK_EQ(copies, 0);
    box.or_else([] { return Optional<Copies>(); });
    CHECK_EQ(copies, 1);
}

TEST(TypesOfTheResult) {
    const Optional<std::string> text = std::string("four");
    const auto size = text.transform(&std::string::size);
    CHECK((std::is_same_v<decltype(size), const Optional<std::size_t>>));
    CHECK_EQ(*size, 4u);
    const auto same = text.transform([](const std::string& s) -> const std::string& { return s; });
    CHECK((std::is_same_v<decltype(same), const Optional<std::string>>));
    CHECK_EQ(*same, *text);
    const auto nested = text.transform([](const std::string&) { return Optional<int>(); });
    CHECK((std::is_same_v<decltype(nested), const Optional<Optional<int>>>));
    CHECK(nested.has_value() && !nested->has_value());
}
