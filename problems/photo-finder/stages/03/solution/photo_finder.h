#pragma once
#include <charconv>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Photo {
    std::string name;
    long bytes;
    int year;
    std::set<std::string> tags;
};

class Filter {
public:
    virtual ~Filter() = default;
    virtual bool matches(const Photo& photo) const = 0;
};

using FilterPtr = std::unique_ptr<Filter>;

namespace detail {

class LargerThan : public Filter {
public:
    explicit LargerThan(long bytes) : bytes_(bytes) {}
    bool matches(const Photo& photo) const override { return photo.bytes > bytes_; }

private:
    long bytes_;
};

class TakenBetween : public Filter {
public:
    TakenBetween(int first, int last) : first_(first), last_(last) {}
    bool matches(const Photo& photo) const override { return first_ <= photo.year && photo.year <= last_; }

private:
    int first_;
    int last_;
};

class HasTag : public Filter {
public:
    explicit HasTag(std::string tag) : tag_(std::move(tag)) {}
    bool matches(const Photo& photo) const override { return photo.tags.contains(tag_); }

private:
    std::string tag_;
};

class Both : public Filter {
public:
    Both(FilterPtr a, FilterPtr b) : a_(std::move(a)), b_(std::move(b)) {}
    bool matches(const Photo& photo) const override { return a_->matches(photo) && b_->matches(photo); }

private:
    FilterPtr a_;
    FilterPtr b_;
};

class Either : public Filter {
public:
    Either(FilterPtr a, FilterPtr b) : a_(std::move(a)), b_(std::move(b)) {}
    bool matches(const Photo& photo) const override { return a_->matches(photo) || b_->matches(photo); }

private:
    FilterPtr a_;
    FilterPtr b_;
};

class Negate : public Filter {
public:
    explicit Negate(FilterPtr filter) : filter_(std::move(filter)) {}
    bool matches(const Photo& photo) const override { return !filter_->matches(photo); }

private:
    FilterPtr filter_;
};

}  // namespace detail

// Photos with more than this number of bytes
inline FilterPtr larger_than(long bytes) { return std::make_unique<detail::LargerThan>(bytes); }

// Photos from these years, both included
inline FilterPtr taken_between(int first_year, int last_year) {
    return std::make_unique<detail::TakenBetween>(first_year, last_year);
}

inline FilterPtr has_tag(std::string tag) { return std::make_unique<detail::HasTag>(std::move(tag)); }

inline FilterPtr both(FilterPtr a, FilterPtr b) { return std::make_unique<detail::Both>(std::move(a), std::move(b)); }
inline FilterPtr either(FilterPtr a, FilterPtr b) { return std::make_unique<detail::Either>(std::move(a), std::move(b)); }
inline FilterPtr negate(FilterPtr filter) { return std::make_unique<detail::Negate>(std::move(filter)); }

// The names of all photos that match, in the order of the archive
inline std::vector<std::string> find_photos(const std::vector<Photo>& photos, const Filter& filter) {
    std::vector<std::string> names;
    for (const Photo& photo : photos)
        if (filter.matches(photo)) names.push_back(photo.name);
    return names;
}

namespace detail {

// One function for each level of the grammar:
//   search    = group { "or" group }
//   group     = part { "and" part }
//   part      = "not" part | "(" search ")" | condition
class SearchParser {
public:
    explicit SearchParser(std::string_view text) : text_(text) { next(); }

    FilterPtr parse() {
        FilterPtr filter = search();
        if (!word_.empty()) fail();
        return filter;
    }

private:
    [[noreturn]] static void fail() { throw std::invalid_argument("parse_filter: wrong search"); }

    // Reads the next word or bracket into word_. It is empty at the end.
    void next() {
        while (!text_.empty() && text_.front() == ' ') text_.remove_prefix(1);
        std::size_t length = text_.find_first_of(" ()");
        if (length == 0) length = 1;
        word_ = text_.substr(0, length);
        text_.remove_prefix(word_.size());
    }

    bool take(std::string_view word) {
        if (word_ != word) return false;
        next();
        return true;
    }

    FilterPtr search() {
        FilterPtr filter = group();
        while (take("or")) filter = either(std::move(filter), group());
        return filter;
    }

    FilterPtr group() {
        FilterPtr filter = part();
        while (take("and")) filter = both(std::move(filter), part());
        return filter;
    }

    FilterPtr part() {
        if (take("not")) return negate(part());
        if (take("(")) {
            FilterPtr filter = search();
            if (!take(")")) fail();
            return filter;
        }
        return condition();
    }

    FilterPtr condition() {
        const std::size_t colon = word_.find(':');
        if (colon == std::string_view::npos) fail();
        const std::string_view kind = word_.substr(0, colon);
        const std::string_view value = word_.substr(colon + 1);
        next();
        if (kind == "tag" && !value.empty()) return has_tag(std::string(value));
        if (kind == "size") return larger_than(number<long>(value));
        if (kind == "year") {
            const std::size_t dash = value.find('-');
            const int first = number<int>(value.substr(0, dash));
            const int last = dash == std::string_view::npos ? first : number<int>(value.substr(dash + 1));
            if (first <= last) return taken_between(first, last);
        }
        fail();
    }

    // Only digits, and nothing else
    template <class T>
    static T number(std::string_view digits) {
        T value{};
        const char* end = digits.data() + digits.size();
        const auto [stop, error] = std::from_chars(digits.data(), end, value);
        if (error != std::errc{} || stop != end || digits.front() == '-') fail();
        return value;
    }

    std::string_view text_;  // not read yet
    std::string_view word_;
};

}  // namespace detail

// Throws std::invalid_argument if the text is not a correct search.
inline FilterPtr parse_filter(std::string_view text) { return detail::SearchParser(text).parse(); }
