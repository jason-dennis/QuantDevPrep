#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

// A disk with numbered files. Every call takes long, so use it carefully.
class Storage {
public:
    virtual ~Storage() = default;

    // Adds bytes to the end of a file. A file that does not exist is created.
    virtual void append(std::int64_t file, std::string_view bytes) = 0;

    // The range must be completely inside the file.
    virtual std::string read(std::int64_t file, std::size_t offset, std::size_t length) = 0;

    virtual void remove(std::int64_t file) = 0;
};
