#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "add.h"
#include "test.h"

TEST(zero) { CHECK_EQ(add(2, 0), 2); }
TEST(wrong_sum) {
    CHECK_EQ(add(2, 3), 5);
    CHECK_EQ(1, 2);  // not reached
}
TEST(wrong_condition) { CHECK(add(1, 1) == 2); }
TEST(wrong_optional) { CHECK_EQ(std::optional<int>{}, 10); }
TEST(wrong_text) { CHECK_EQ(std::string("a\"b\n"), "ab"); }
TEST(wrong_vector) { CHECK_EQ((std::vector<int>{1, 2}), (std::vector<int>{2, 1})); }
TEST(wrong_table) {
    qdp::check_table(QDP_HERE(trades), {"id", "qty"}, {{"1", "50"}}, {{"1", "60"}, {"2", "5"}});
}
TEST(throws) { throw std::runtime_error("boom"); }
TEST(fails_in_thread) {
    std::thread t([] { CHECK_EQ(add(1, 1), 2); });
    t.join();
}
TEST(signed_and_unsigned) { CHECK_EQ(std::uint64_t{100}, 100); }
