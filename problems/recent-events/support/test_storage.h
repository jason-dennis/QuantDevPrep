// Used by the tests: a disk in memory that counts all calls.
#pragma once
#include <cstdlib>
#include <cstring>
#include <map>
#include <stdexcept>

#include "storage.h"

class TestStorage : public Storage {
public:
    TestStorage() = default;
    TestStorage(const TestStorage&) = delete;
    TestStorage& operator=(const TestStorage&) = delete;
    ~TestStorage() override {
        for (auto& [id, file] : files_) std::free(file.data);
    }

    void append(std::int64_t id, std::string_view bytes) override {
        ++appends;
        File& file = files_[id];
        if (file.size + bytes.size() > file.room) {
            file.room = 2 * (file.size + bytes.size());
            file.data = static_cast<char*>(std::realloc(file.data, file.room));
        }
        if (!bytes.empty()) std::memcpy(file.data + file.size, bytes.data(), bytes.size());
        file.size += bytes.size();
        total_ += bytes.size();
    }

    std::string read(std::int64_t id, std::size_t offset, std::size_t length) override {
        ++reads;
        const File& file = files_.at(id);
        if (offset > file.size || length > file.size - offset) throw std::out_of_range("Storage: read");
        return length == 0 ? std::string() : std::string(file.data + offset, length);
    }

    void remove(std::int64_t id) override {
        const auto file = files_.find(id);
        if (file == files_.end()) throw std::out_of_range("Storage: remove");
        total_ -= file->second.size;
        std::free(file->second.data);
        files_.erase(file);
    }

    std::size_t files() const { return files_.size(); }
    std::size_t bytes() const { return total_; }

    int appends = 0;
    int reads = 0;

private:
    struct File {
        char* data = nullptr;
        std::size_t size = 0;
        std::size_t room = 0;
    };

    std::map<std::int64_t, File> files_;
    std::size_t total_ = 0;
};
