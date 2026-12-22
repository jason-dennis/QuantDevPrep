#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "contract_sheet.h"
#include "test.h"

using Views = std::vector<std::string_view>;

TEST(BracketsThatAreNotTags) {
    const std::string text = "[] [:x] [time] [Time:1] [a b:2] [t2:3] [see [time:4]] [a:]";
    const std::vector<Tag> tags = read_tags(text);
    CHECK_EQ(tags.size(), 2u);
    CHECK_EQ(tags[0].body, std::string_view("4"));
    CHECK_EQ(tags[1].kind, std::string_view("a"));
    CHECK_EQ(tags[1].body, std::string_view(""));
    CHECK(read_tags("").empty());
    CHECK(read_tags("[abc]").empty());
}

TEST(TheKindHasToMatchCompletely) {
    CHECK(find_tags("[times:1] [tim:2]", "time").empty());
    CHECK(find_tags("[a:1]", "").empty());
}

TEST(BodiesAreNotTrimmed) {
    CHECK(find_tags("[time: 1 \n] [time::]", "time") == (Views{" 1 \n", ":"}));
}

TEST(ViewsIntoTheText) {
    const std::string text = "abc [time:1]";
    CHECK(find_tags(text, "time")[0].data() == text.data() + 10);
    CHECK(read_tags(text)[0].kind.data() == text.data() + 5);
}

TEST(TheLineWhereABracketEnds) {
    // The bracket is still open at the start of the third line, but not of the fourth.
    const Sheet sheet("%\n|A\n%\n|[\n|] x\n|y\n%\n|[a:\n%] z\n%\n|w");
    CHECK_EQ(sheet.row_count(), 3u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("[\n|] x"));
    CHECK_EQ(sheet.cell(0, 1), std::string_view("y"));
    CHECK_EQ(sheet.cell(1, 0), std::string_view("[a:\n%] z"));
    CHECK_EQ(sheet.cell(2, 0), std::string_view("w"));
}

TEST(SeveralBracketsInOneLine) {
    const Sheet sheet("%\n|A\n%\n|[a:1] [b:\n|2 [c:3]\n|4] [d:\n|5]\n|6");
    CHECK_EQ(sheet.row_count(), 1u);
    CHECK_EQ(sheet.cell(0, 0), std::string_view("[a:1] [b:\n|2 [c:3]\n|4] [d:\n|5]"));
    CHECK_EQ(sheet.cell(0, 1), std::string_view("6"));
}

TEST(BracketsBeforeTheTable) {
    const Sheet sheet("[note:\n%\n|X\n]\n%\n|A\n%\n|1");
    CHECK_EQ(*sheet.column("A"), 0u);
    CHECK_EQ(sheet.row_count(), 1u);
}

TEST(VeryDeepNesting) {
    constexpr std::size_t kDepth = 100'000;
    std::string text;
    for (std::size_t i = 0; i < kDepth; ++i) text += i % 2 ? "[a:" : "[b:";
    text += "x";
    text.append(kDepth, ']');
    CHECK_EQ(read_tags(text).size(), 1u);
    const Views bodies = find_tags(text, "a");
    CHECK_EQ(bodies.size(), kDepth / 2);
    CHECK_EQ(bodies.back(), std::string_view("x"));
    const Sheet sheet("%\n|A\n%\n|" + text);
    CHECK_EQ(sheet.cell(0, 0).size(), text.size());
}
