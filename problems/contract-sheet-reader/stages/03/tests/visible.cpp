#include <string>
#include <string_view>
#include <vector>

#include "contract_sheet.h"
#include "test.h"

TEST(ForgottenClosingBracket) {
    const Sheet sheet(
        "%\n"
        "| Hours\n"
        "%\n"
        "| 09:00 [note:closed on Monday\n"
        "| 14:30 [time:14:30]\n");
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("09:00 [note:closed on Monday"));
    CHECK_EQ(sheet.cell(0, 1), std::string_view("14:30 [time:14:30]"));
    CHECK(sheet.mistakes() == (std::vector<Mistake>{{4, 9, '['}}));
}

TEST(NoMistakes) {
    const Sheet sheet("%\n|A\n%\n|[a:[b:1]]");
    CHECK(sheet.mistakes().empty());
}

TEST(TagsNextToMistakes) {
    const std::string text = "] [note:x [time:1] ] ] [time:2 [time:3]";
    CHECK_EQ(read_tags(text).size(), 2u);
    CHECK(find_tags(text, "time") == (std::vector<std::string_view>{"1", "3"}));
}
