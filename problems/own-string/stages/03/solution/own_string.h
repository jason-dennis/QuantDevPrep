#pragma once
#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <string_view>
#include <type_traits>
#include <utility>

class String {
public:
    // Texts up to this length are stored inside of the object.
    static constexpr std::size_t kInside = 15;

    String() = default;
    String(std::string_view text) { append(text); }
    String(const char* text) : String(std::string_view(text)) {}

    ~String() {
        if (!is_inside()) delete[] data_;
    }

    String(const String& other) : String(std::string_view(other)) {}

    String(String&& other) noexcept { take(other); }

    String& operator=(const String& other) {
        if (this != &other) *this = String(other);  // If this throws, nothing has changed yet.
        return *this;
    }

    String& operator=(String&& other) noexcept {
        if (this != &other) {
            if (!is_inside()) delete[] data_;
            take(other);
        }
        return *this;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // How many characters fit without new memory
    std::size_t capacity() const { return capacity_; }

    // The text with a '\0' behind it
    const char* c_str() const { return data_; }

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
            if (!is_inside()) delete[] data_;
            data_ = memory;
            capacity_ = capacity;
        } else if (!text.empty()) {
            std::memcpy(data_ + size_, text.data(), text.size());
        }
        size_ += text.size();
        data_[size_] = '\0';
        return *this;
    }

    String& operator+=(std::string_view text) { return append(text); }

    // At least this many characters fit without new memory after this call.
    void reserve(std::size_t capacity) {
        if (capacity <= capacity_) return;
        char* memory = new char[capacity + 1];
        std::memcpy(memory, data_, size_ + 1);
        if (!is_inside()) delete[] data_;
        data_ = memory;
        capacity_ = capacity;
    }

    // Puts all texts together. Asks for memory at most once.
    static String concat(std::initializer_list<std::string_view> texts) {
        std::size_t size = 0;
        for (const std::string_view text : texts) size += text.size();
        String result;
        result.reserve(size);
        for (const std::string_view text : texts) result.append(text);
        return result;
    }

    friend String operator+(const String& a, std::string_view b) { return concat({a, b}); }

    // The left side is a temporary object, so its memory can be used again.
    friend String operator+(String&& a, std::string_view b) { return std::move(a.append(b)); }

    // One template for everything that can become a string_view. Two versions would be ambiguous for "text".
    template <class S>
        requires std::is_convertible_v<const S&, std::string_view>
    friend bool operator==(const String& a, const S& b) {
        return std::string_view(a) == std::string_view(b);
    }
    template <class S>
        requires std::is_convertible_v<const S&, std::string_view>
    friend auto operator<=>(const String& a, const S& b) {
        return std::string_view(a) <=> std::string_view(b);
    }

private:
    bool is_inside() const { return data_ == inside_; }

    // This object has no memory from the heap. The other one is empty after that.
    void take(String& other) noexcept {
        if (other.is_inside()) {
            // An address inside of the other object would be useless here.
            std::memcpy(inside_, other.inside_, sizeof(inside_));
            data_ = inside_;
        } else {
            data_ = other.data_;
        }
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = other.inside_;
        other.size_ = 0;
        other.capacity_ = kInside;
        other.inside_[0] = '\0';
    }

    char* data_ = inside_;
    std::size_t size_ = 0;
    std::size_t capacity_ = kInside;
    char inside_[kInside + 1] = {};
};
