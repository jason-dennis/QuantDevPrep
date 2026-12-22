#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "contract_sheet.h"
#include "test.h"

using Mistakes = std::vector<Mistake>;

TEST(MistakesEverywhere) {
    const Sheet sheet("a]\n% [\n|A]\n%\n]\n|B\n%\n|1");
    // The bracket in line 2 is closed in line 3. That is why line 3 is no cell,
    // and the first row with cells is the one with B.
    CHECK(!sheet.column("A").has_value());
    CHECK_EQ(*sheet.column("B"), 0u);
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("1"));
    CHECK(sheet.mistakes() == (Mistakes{{1, 2, ']'}, {5, 1, ']'}}));
}

TEST(PageWithoutATable) {
    const Sheet sheet("[\n\n  ]]");
    CHECK_EQ(sheet.row_count(), 0u);
    CHECK(sheet.mistakes() == (Mistakes{{3, 4, ']'}}));
}

TEST(TheInnerBracketGetsThePartner) {
    const Sheet sheet("%\n|A\n%\n|[a: [b:\n|1]\n|2");
    CHECK_EQ(sheet.cell(0, 0), std::string_view("[a: [b:\n|1]"));
    CHECK_EQ(sheet.cell(0, 1), std::string_view("2"));
    CHECK(sheet.mistakes() == (Mistakes{{4, 2, '['}}));
    CHECK_EQ(read_tags(sheet.cell(0, 0))[0].kind, std::string_view("b"));
}

TEST(MistakeOnTheLastCharacter) {
    const Sheet sheet("%\n|A\n%\n|1[");
    CHECK_EQ(sheet.cell(0, 0), std::string_view("1["));
    CHECK(sheet.mistakes() == (Mistakes{{4, 3, '['}}));
    CHECK(read_tags("[abc").empty());
    CHECK(read_tags("[").empty());
}

TEST(CopiesKeepTheMistakes) {
    const Sheet sheet("[");
    const Sheet copy = sheet;
    CHECK(copy.mistakes() == sheet.mistakes());
}

TEST(ManyMistakes) {
    constexpr std::size_t kCount = 200'000;
    std::string text = "%\n|A\n";
    for (std::size_t i = 0; i < kCount; ++i) text += "%\n|[a:\n";
    const Sheet sheet(text);
    CHECK_EQ(sheet.row_count(), kCount);
    CHECK_EQ(sheet.mistakes().size(), kCount);
    CHECK(sheet.mistakes().back() == (Mistake{2 + 2 * kCount, 2, '['}));
    CHECK(read_tags(text).empty());
    CHECK(find_tags(text, "a").empty());
}
