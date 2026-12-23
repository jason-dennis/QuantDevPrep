#pragma once
#include <cstddef>
#include <string>
#include <string_view>

class Editor {
public:
    // Inserts text at the cursor.
    void type(std::string_view text) { (void)text; }

    // Removes up to `count` characters before the cursor. Returns how many it removed.
    std::size_t erase(std::size_t count) {
        (void)count;
        return 0;
    }

    // Moves the cursor. Returns its new position.
    std::size_t move_to(std::size_t position) {
        (void)position;
        return 0;
    }

    const std::string& text() const { return text_; }
    std::size_t cursor() const { return 0; }

private:
    std::string text_;
};
