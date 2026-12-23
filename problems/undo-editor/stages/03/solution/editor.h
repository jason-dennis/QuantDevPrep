#pragma once
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Editor {
public:
    // Inserts text at the cursor.
    void type(std::string_view text) {
        if (text.empty()) return;
        if (typing_ && !undo_.empty()) {
            // The text goes on where the last step ended, so it belongs to this step.
            Change& last = undo_.back().back();
            text_.insert(cursor_, text);
            cursor_ += text.size();
            last.added += text;
            return;
        }
        do_change({cursor_, "", std::string(text)});
        typing_ = depth_ == 0;
    }

    // Removes up to `count` characters before the cursor. Returns how many it removed.
    std::size_t erase(std::size_t count) {
        count = std::min(count, cursor_);
        if (count > 0) do_change({cursor_ - count, text_.substr(cursor_ - count, count), ""});
        return count;
    }

    // Moves the cursor. Returns its new position.
    std::size_t move_to(std::size_t position) {
        typing_ = false;
        cursor_ = std::min(position, text_.size());
        return cursor_;
    }

    bool undo() {
        if (depth_ > 0 || undo_.empty()) return false;
        typing_ = false;
        const Step& step = undo_.back();
        for (auto change = step.rbegin(); change != step.rend(); ++change) apply_backwards(*change);
        redo_.push_back(std::move(undo_.back()));
        undo_.pop_back();
        return true;
    }

    bool redo() {
        if (depth_ > 0 || redo_.empty()) return false;
        typing_ = false;
        for (const Change& change : redo_.back()) apply(change);
        undo_.push_back(std::move(redo_.back()));
        redo_.pop_back();
        return true;
    }

    // Everything until the matching end_group is one step.
    void begin_group() {
        typing_ = false;
        if (depth_++ == 0) group_is_new_ = true;
    }

    void end_group() {
        if (depth_ == 0) throw std::logic_error("Editor: end_group without begin_group");
        typing_ = false;
        --depth_;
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
    using Step = std::vector<Change>;

    void apply(const Change& c) {
        text_.replace(c.position, c.removed.size(), c.added);
        cursor_ = c.position + c.added.size();
    }

    void apply_backwards(const Change& c) {
        text_.replace(c.position, c.added.size(), c.removed);
        cursor_ = c.position + c.removed.size();
    }

    void do_change(Change change) {
        typing_ = false;
        apply(change);
        redo_.clear();
        if (depth_ == 0 || group_is_new_) undo_.emplace_back();
        group_is_new_ = false;
        undo_.back().push_back(std::move(change));
    }

    std::string text_;
    std::size_t cursor_ = 0;
    std::vector<Step> undo_;
    std::vector<Step> redo_;
    bool typing_ = false;        // the last action was typing outside of a group
    int depth_ = 0;              // of open groups
    bool group_is_new_ = false;  // and has no change yet
};
