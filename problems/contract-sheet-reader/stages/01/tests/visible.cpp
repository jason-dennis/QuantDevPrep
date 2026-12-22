#include <optional>
#include <string>
#include <string_view>

#include "contract_sheet.h"
#include "test.h"

namespace {
const std::string kPage =
    "Contracts, please keep this up to date!\n"
    "%\n"
    "| Contract\n"
    "| Hours\n"
    "| Expiry\n"
    "%\n"
    "| Crude Oil\n"
    "| 09:00 to 14:30,\n"
    "  closed on holidays\n"
    "| third Friday\n"
    "% new since May\n"
    "| Gold\n"
    "| 08:20 to 13:30\n";
}  // namespace

TEST(ExampleFromTheDescription) {
    const Sheet sheet(kPage);
    CHECK_EQ(sheet.row_count(), 2u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("Crude Oil"));
    CHECK_EQ(sheet.cell(0, 1), std::string_view("09:00 to 14:30,\n  closed on holidays"));
    CHECK_EQ(sheet.cell(0, 2), std::string_view("third Friday"));
    CHECK_EQ(sheet.cell(1, 0), std::string_view("Gold"));
    CHECK_EQ(sheet.cell(1, 2), std::string_view(""));
}

TEST(ColumnsByTitle) {
    const Sheet sheet(kPage);
    CHECK(sheet.column("Contract") == std::optional<std::size_t>(0));
    CHECK(sheet.column("Expiry") == std::optional<std::size_t>(2));
    CHECK(!sheet.column("Price").has_value());
}

TEST(SeparatorsInTheMiddleOfALine) {
    const Sheet sheet("%\n| Fee\n%\n| 5 % | or less\n");
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("5 % | or less"));
}
