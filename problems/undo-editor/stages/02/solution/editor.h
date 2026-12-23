#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Editor {
public:
    // Inserts text at the cursor.
    void type(std::string_view text) {
        if (text.empty()) return;
        do_change({cursor_, "", std::string(text)});
    }

    // Removes up to `count` characters before the cursor. Returns how many it removed.
    std::size_t erase(std::size_t count) {
        count = std::min(count, cursor_);
        if (count > 0) do_change({cursor_ - count, text_.substr(cursor_ - count, count), ""});
        return count;
    }

    // Moves the cursor. Returns its new position.
    std::size_t move_to(std::size_t position) {
        cursor_ = std::min(position, text_.size());
        return cursor_;
    }

    bool undo() {
        if (undo_.empty()) return false;
        apply_backwards(undo_.back());
        redo_.push_back(std::move(undo_.back()));
        undo_.pop_back();
        return true;
    }

    bool redo() {
        if (redo_.empty()) return false;
        apply(redo_.back());
        undo_.push_back(std::move(redo_.back()));
        redo_.pop_back();
        return true;
    }

    const std::string& text() const { return text_; }
    std::size_t cursor() const { return cursor_; }

private:
    // At this position, one text was replaced by another one.
    struct Change {
        std::size_t position;
        std::string removed;
        std::string added;
    };

    void apply(const Change& c) {
        text_.replace(c.position, c.removed.size(), c.added);
        cursor_ = c.position + c.added.size();
    }

    void apply_backwards(const Change& c) {
        text_.replace(c.position, c.added.size(), c.removed);
        cursor_ = c.position + c.removed.size();
    }

    void do_change(Change change) {
        apply(change);
        undo_.push_back(std::move(change));
        redo_.clear();
    }

    std::string text_;
    std::size_t cursor_ = 0;
    std::vector<Change> undo_;
    std::vector<Change> redo_;
};
