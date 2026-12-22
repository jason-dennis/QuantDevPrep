#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "contract_sheet.h"
#include "test.h"

TEST(EmptyPages) {
    for (const char* page : {"", "\n", "no table here", "| no row\n| at all", "%", "%\n%\n%\n"}) {
        const Sheet sheet{std::string(page)};
        CHECK_EQ(sheet.row_count(), 0u);
        CHECK(!sheet.column("").has_value());
    }
}

TEST(OnlyTitles) {
    const Sheet sheet("%\n|A\n|B");
    CHECK_EQ(sheet.row_count(), 0u);
    CHECK_EQ(*sheet.column("B"), 1u);
}

TEST(RowsWithoutCellsAreSkipped) {
    const Sheet sheet("%\n%\n|A\n%\njust text\n%\n|1\n% comment | not a cell\n%\n|2\n%");
    CHECK_EQ(*sheet.column("A"), 0u);
    CHECK_EQ(sheet.row_count(), 2u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("1"));
    CHECK_EQ(sheet.cell(1, 0), std::string_view("2"));
}

TEST(TextBeforeTheFirstCell) {
    const Sheet sheet("| not yet\n%\n|A\n%\nignored\n|1");
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("1"));
}

TEST(EmptyCellsAreCells) {
    const Sheet sheet("%\n|A\n|\n|A\n%\n|\n|  \n|x\n%\n|\n");
    CHECK_EQ(*sheet.column("A"), 0u);
    CHECK_EQ(*sheet.column(""), 1u);
    CHECK_EQ(sheet.row_count(), 2u);
    CHECK_EQ(sheet.cell(0, 1), std::string_view(""));
    CHECK_EQ(sheet.cell(0, 2), std::string_view("x"));
    CHECK_EQ(sheet.cell(1, 0), std::string_view(""));
}

TEST(WindowsLineEndings) {
    const Sheet sheet("%\r\n| A\r\n| B\t\r\n%\r\n| 1\r\n\r\n| 2 \r\n  3\r\n");
    CHECK_EQ(*sheet.column("B"), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("1"));
    CHECK_EQ(sheet.cell(0, 1), std::string_view("2 \r\n  3"));
}

TEST(SpacesBeforeASeparator) {
    const Sheet sheet("%\n|A\n%\n|1\n |2\n %\n");
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("1\n |2\n %"));
}

TEST(RowsThatDoNotExist) {
    const Sheet sheet("%\n|A\n%\n|1");
    CHECK_EQ(sheet.cell(0, 1'000'000), std::string_view(""));
    bool thrown = false;
    try {
        sheet.cell(1, 0);
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(CopiesAndMovesWorkOnTheirOwn) {
    for (const std::string& value : {std::string("7"), std::string(500, '7')}) {
        auto original = std::make_unique<Sheet>("%\n|A\n%\n|" + value);
        const Sheet copy = *original;
        const Sheet moved = std::move(*original);
        original.reset();
        CHECK_EQ(copy.cell(0, 0), std::string_view(value));
        CHECK_EQ(moved.cell(0, 0), std::string_view(value));
        CHECK_EQ(*copy.column("A"), 0u);
        CHECK_EQ(*moved.column("A"), 0u);
    }
}

TEST(CellsAreNotCopied) {
    const Sheet sheet("%\n|A\n%\n|some text");
    CHECK(sheet.cell(0, 0).data() == sheet.cell(0, 0).data());
}
