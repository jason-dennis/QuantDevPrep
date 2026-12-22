// QuantDevPrep test header.
//
//   TEST(name) { ... }           defines a test
//   CHECK(condition)             fails if the condition is false
//   CHECK_EQ(actual, expected)   fails unless actual == expected
//
// A test stops at its first failed check. Each test runs in its own process.
// For a table of expected and actual rows, see qdp::check_table below.
#pragma once
#include <exception>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "qdp/report.h"
#include "qdp/to_text.h"

namespace qdp {

struct Where {
    const char* file;
    int line;
    const char* expression;
};
using Row = std::vector<std::string>;

namespace detail {

struct TestCase {
    const char* name;
    const char* file;
    int line;
    void (*body)();
};
struct CheckFailed {};

inline std::vector<TestCase>& tests() {
    static std::vector<TestCase> all;
    return all;
}
inline bool add_test(const char* name, const char* file, int line,
                     void (*body)()) {
    tests().push_back({name, file, line, body});
    return true;
}
inline std::thread::id& test_thread() {
    static std::thread::id id;
    return id;
}

inline void fail(const Where& where, const std::string& extra) {
    write_line("{\"type\":\"failure\",\"file\":" + json(where.file) +
               ",\"line\":" + std::to_string(where.line) +
               ",\"expression\":" + json(where.expression) + extra + "}");
    // Only the test's own thread can unwind to the runner. A failure in a
    // helper thread is recorded and that thread carries on.
    if (std::this_thread::get_id() == test_thread()) throw CheckFailed{};
}

template <class T>
concept PlainInteger =
    std::is_integral_v<T> && !std::is_same_v<T, bool> &&
    !std::is_same_v<T, char> && !std::is_same_v<T, wchar_t> &&
    !std::is_same_v<T, char8_t> && !std::is_same_v<T, char16_t> &&
    !std::is_same_v<T, char32_t>;

template <class A, class B>
bool equal(const A& a, const B& b) {
    if constexpr (PlainInteger<A> && PlainInteger<B>)
        return std::cmp_equal(a, b);
    else
        return static_cast<bool>(a == b);
}

template <class A, class B>
void check_eq(const Where& where, const A& actual, const B& expected) {
    if (equal(actual, expected)) return;
    fail(where, ",\"expected\":" + json(to_text(expected)) +
                    ",\"actual\":" + json(to_text(actual)));
}

inline std::string json_rows(const std::vector<Row>& rows) {
    std::string out = "[";
    for (std::size_t r = 0; r < rows.size() && r < 100; ++r) {
        out += r ? ",[" : "[";
        for (std::size_t c = 0; c < rows[r].size(); ++c)
            out += (c ? "," : "") + json(rows[r][c], 200);
        out += "]";
    }
    return out + "]";
}

}  // namespace detail

// Fails unless both tables have the same rows. The app shows them side by side
// and marks the cells that differ. Wrap it in a macro in support/. For example,
// CHECK_TRADES(actual, ...) can expand to:
//
//   qdp::check_table(QDP_HERE(actual), {"id", "price"},
//                    rows(actual), rows(std::vector<Trade> __VA_ARGS__))
inline void check_table(const Where& where, const Row& columns,
                        const std::vector<Row>& actual,
                        const std::vector<Row>& expected) {
    if (actual == expected) return;
    detail::fail(where, ",\"columns\":" + detail::json_rows({columns}) +
                            ",\"expectedRows\":" + detail::json_rows(expected) +
                            ",\"actualRows\":" + detail::json_rows(actual));
}

}  // namespace qdp

#define QDP_HERE(expression) (::qdp::Where{__FILE__, __LINE__, #expression})

#define TEST(name)                                                      \
    static void qdp_test_##name();                                      \
    [[maybe_unused]] static const bool qdp_added_##name =               \
        ::qdp::detail::add_test(#name, __FILE__, __LINE__,              \
                                &qdp_test_##name);                      \
    static void qdp_test_##name()

#define CHECK(...)                                                      \
    do {                                                                \
        if (!static_cast<bool>(__VA_ARGS__))                            \
            ::qdp::detail::fail(QDP_HERE((__VA_ARGS__)), "");           \
    } while (false)

#define CHECK_EQ(actual, expected)                                      \
    ::qdp::detail::check_eq(QDP_HERE(actual), (actual), (expected))
