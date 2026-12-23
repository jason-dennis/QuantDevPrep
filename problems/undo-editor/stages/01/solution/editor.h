#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

class Editor {
public:
    // Inserts text at the cursor.
    void type(std::string_view text) {
        if (text.empty()) return;
        text_.insert(cursor_, text);
        cursor_ += text.size();
    }

    // Removes up to `count` characters before the cursor. Returns how many it removed.
    std::size_t erase(std::size_t count) {
        count = std::min(count, cursor_);
        cursor_ -= count;
        text_.erase(cursor_, count);
        return count;
    }

    // Moves the cursor. Returns its new position.
    std::size_t move_to(std::size_t position) {
        cursor_ = std::min(position, text_.size());
        return cursor_;
    }

    const std::string& text() const { return text_; }
    std::size_t cursor() const { return cursor_; }

private:

    std::string text_;
    std::size_t cursor_ = 0;
};
