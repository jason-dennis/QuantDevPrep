#pragma once
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string_view>
#include <utility>

class String {
public:
    String() = default;
    String(std::string_view text) { append(text); }
    String(const char* text) : String(std::string_view(text)) {}

    ~String() {
        delete[] data_;
    }

    String(const String& other) : String(std::string_view(other)) {}

    String(String&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0)) {}

    String& operator=(const String& other) {
        if (this != &other) *this = String(other);  // If this throws, nothing has changed yet.
        return *this;
    }

    String& operator=(String&& other) noexcept {
        // The old memory is deleted together with this temporary object.
        String temporary(std::move(other));
        std::swap(data_, temporary.data_);
        std::swap(size_, temporary.size_);
        std::swap(capacity_, temporary.capacity_);
        return *this;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // How many characters fit without new memory
    std::size_t capacity() const { return capacity_; }

    // The text with a '\0' behind it
    const char* c_str() const { return data_ ? data_ : ""; }

    char& operator[](std::size_t i) { return data_[i]; }
    const char& operator[](std::size_t i) const { return data_[i]; }

    operator std::string_view() const { return {c_str(), size_}; }

    String& append(std::string_view text) {
        if (size_ + text.size() > capacity_) {
            // text can be a part of this string, so copy it before the old memory is deleted.
            const std::size_t capacity = std::max(size_ + text.size(), 2 * capacity_);
            char* memory = new char[capacity + 1];
            std::memcpy(memory, c_str(), size_);
            if (!text.empty()) std::memcpy(memory + size_, text.data(), text.size());
            delete[] data_;
            data_ = memory;
            capacity_ = capacity;
        } else if (!text.empty()) {
            std::memcpy(data_ + size_, text.data(), text.size());
        }
        size_ += text.size();
        if (data_) data_[size_] = '\0';
        return *this;
    }

    String& operator+=(std::string_view text) { return append(text); }

private:
    char* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
