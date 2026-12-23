#pragma once
#include <memory>
#include <set>
#include <string>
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

// Photos with more than this number of bytes
inline FilterPtr larger_than(long bytes) {
    (void)bytes;
    return nullptr;
}

// Photos from these years, both included
inline FilterPtr taken_between(int first_year, int last_year) {
    (void)first_year;
    (void)last_year;
    return nullptr;
}

inline FilterPtr has_tag(std::string tag) {
    (void)tag;
    return nullptr;
}

// The names of all photos that match, in the order of the archive
inline std::vector<std::string> find_photos(const std::vector<Photo>& photos, const Filter& filter) {
    (void)photos;
    (void)filter;
    return {};
}
