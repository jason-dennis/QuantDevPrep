#pragma once
#include <memory>
#include <set>
#include <string>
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
