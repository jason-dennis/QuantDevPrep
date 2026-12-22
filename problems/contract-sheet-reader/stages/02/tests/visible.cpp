#include <string>
#include <string_view>
#include <vector>

#include "contract_sheet.h"
#include "test.h"

using Views = std::vector<std::string_view>;

TEST(OutermostTags) {
    const std::string text =
        "[time:09:00-14:30] and [note:short day, only [time:09:00-13:00], see [this mail]]";
    const std::vector<Tag> tags = read_tags(text);
    CHECK_EQ(tags.size(), 2u);
    CHECK_EQ(tags[0].kind, std::string_view("time"));
    CHECK_EQ(tags[0].body, std::string_view("09:00-14:30"));
    CHECK_EQ(tags[1].kind, std::string_view("note"));
    CHECK_EQ(tags[1].body, std::string_view("short day, only [time:09:00-13:00], see [this mail]"));
}

TEST(TagsAtAnyDepth) {
    const std::string text = "[time:1] [note:a [time:2 [time:3]] b [time:4]] [time:5]";
    CHECK(find_tags(text, "time") == (Views{"1", "2 [time:3]", "3", "4", "5"}));
    CHECK_EQ(find_tags(text, "note").size(), 1u);
    CHECK(find_tags(text, "date").empty());
}

TEST(SeparatorsInsideBrackets) {
    const Sheet sheet(
        "%\n"
        "| Contract\n"
        "| Hours\n"
        "%\n"
        "| Gold [note:two cells?\n"
        "| no, still a note\n"
        "% and still\n"
        "]\n"
        "| [time:08:20-13:30]\n");
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0),
             std::string_view("Gold [note:two cells?\n| no, still a note\n% and still\n]"));
    CHECK_EQ(find_tags(sheet.cell(0, 1), "time")[0], std::string_view("08:20-13:30"));
}
