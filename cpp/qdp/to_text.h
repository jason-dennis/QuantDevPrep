// Turns values into text for "expected" and "actual".
#pragma once
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace qdp {

template <class T>
std::string to_text(const T& value);

namespace detail {

template <class T>
concept Range = requires(const T& t) { t.begin() != t.end(); *t.begin(); };
template <class T>
concept Streamable = requires(std::ostream& out, const T& t) { out << t; };
template <class T>
struct IsOptional : std::false_type {};
template <class T>
struct IsOptional<std::optional<T>> : std::true_type {};
template <class T>
struct IsSmartPointer : std::false_type {};
template <class T, class D>
struct IsSmartPointer<std::unique_ptr<T, D>> : std::true_type {};
template <class T>
struct IsSmartPointer<std::shared_ptr<T>> : std::true_type {};
template <class T>
concept TupleLike = requires { std::tuple_size<T>::value; };

inline std::string pointer_text(const volatile void* p) {
    if (!p) return "nullptr";
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%p", const_cast<const void*>(p));
    return buffer;
}

inline std::string quoted(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else if (c == '\r') out += "\\r";
        else if (c == '"' || c == '\\') (out += '\\') += c;
        else out += c;
    }
    return out + "\"";
}

// The shortest form that reads back as the same number.
template <class T>
std::string float_text(T value) {
    char buffer[64];
    for (int digits = 6; digits <= 21; ++digits) {
        std::snprintf(buffer, sizeof buffer, "%.*Lg", digits,
                      static_cast<long double>(value));
        if (static_cast<T>(std::strtold(buffer, nullptr)) == value) break;
    }
    return buffer;
}

}  // namespace detail

// Handles numbers, strings, enums, pointers, optionals, pairs, tuples and
// containers. Other types need an operator<<.
template <class T>
std::string to_text(const T& value) {
    using U = std::remove_cv_t<T>;
    if constexpr (std::is_same_v<U, bool>) {
        return value ? "true" : "false";
    } else if constexpr (std::is_same_v<U, std::nullptr_t>) {
        return "nullptr";
    } else if constexpr (std::is_same_v<U, std::nullopt_t>) {
        return "nullopt";
    } else if constexpr (std::is_same_v<U, char>) {
        return std::string("'") + value + "'";
    } else if constexpr (std::is_convertible_v<const T&, std::string_view>) {
        if constexpr (std::is_pointer_v<U>)
            if (!value) return "nullptr";
        return detail::quoted(std::string_view(value));
    } else if constexpr (std::is_integral_v<U>) {
        if constexpr (requires { std::to_string(value); })
            return std::to_string(value);
        else
            return std::to_string(static_cast<long long>(value));
    } else if constexpr (std::is_floating_point_v<U>) {
        return detail::float_text(value);
    } else if constexpr (detail::IsOptional<U>::value) {
        return value ? to_text(*value) : "nullopt";
    } else if constexpr (detail::IsSmartPointer<U>::value) {
        return detail::pointer_text(value.get());
    } else if constexpr (detail::Streamable<T> && !std::is_pointer_v<U> &&
                         !std::is_array_v<U>) {
        std::ostringstream out;
        out << value;
        return out.str();
    } else if constexpr (std::is_enum_v<U>) {
        return to_text(static_cast<std::underlying_type_t<U>>(value));
    } else if constexpr (std::is_pointer_v<U>) {
        if constexpr (std::is_function_v<std::remove_pointer_t<U>>)
            return value ? "function" : "nullptr";
        else
            return detail::pointer_text(value);
    } else if constexpr (detail::Range<T>) {
        std::string out = "{";
        std::size_t shown = 0;
        for (const auto& item : value) {
            if (shown > 0) out += ", ";
            if (shown++ == 100) {
                out += "...";
                break;
            }
            out += to_text(item);
        }
        return out + "}";
    } else if constexpr (detail::TupleLike<U>) {
        std::string out = "{";
        std::apply(
            [&](const auto&... items) {
                std::size_t i = 0;
                ((out += (i++ ? ", " : "") + to_text(items)), ...);
            },
            value);
        return out + "}";
    } else {
        return "(value without operator<<)";
    }
}

}  // namespace qdp
