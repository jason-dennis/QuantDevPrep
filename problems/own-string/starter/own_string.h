#pragma once
#include <cstddef>
#include <string_view>

class String {
public:
    String() = default;
    String(std::string_view text) { (void)text; }
    String(const char* text) { (void)text; }

    std::size_t size() const { return 0; }
    bool empty() const { return true; }

    // How many characters fit without new memory
    std::size_t capacity() const { return 0; }

    // The text with a '\0' behind it
    const char* c_str() const { return data_; }

    char& operator[](std::size_t i) { return data_[i]; }
    const char& operator[](std::size_t i) const { return data_[i]; }

    operator std::string_view() const { return {data_, size()}; }

    String& append(std::string_view text) {
        (void)text;
        return *this;
    }
    String& operator+=(std::string_view text) { return append(text); }

private:
    char data_[1] = {};
};
