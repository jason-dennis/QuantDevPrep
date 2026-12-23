#pragma once
#include <cstddef>

// Every element inherits from this class.
class Link {
public:
    Link() = default;
    Link(const Link&) = delete;
    Link& operator=(const Link&) = delete;

    // Whether the element is in a list now
    bool is_linked() const { return next_ != nullptr; }

private:
    template <class T>
    friend class IntrusiveList;

    void insert_before(Link& position) {
        next_ = &position;
        previous_ = position.previous_;
        previous_->next_ = this;
        position.previous_ = this;
    }

    void unlink() {
        if (!next_) return;
        previous_->next_ = next_;
        next_->previous_ = previous_;
        next_ = previous_ = nullptr;
    }

    Link* next_ = nullptr;
    Link* previous_ = nullptr;
};

// The elements belong to somebody else. The list only connects them.
template <class T>
class IntrusiveList {
public:
    IntrusiveList() { end_.next_ = end_.previous_ = &end_; }

    ~IntrusiveList() {
        clear();
    }

    IntrusiveList(const IntrusiveList&) = delete;
    IntrusiveList& operator=(const IntrusiveList&) = delete;

    void push_front(T& element) { insert(*end_.next_, element); }
    void push_back(T& element) { insert(end_, element); }

    static void remove(T& element) { link_of(element).unlink(); }

    T* front() const { return empty() ? nullptr : &element_of(*end_.next_); }
    T* back() const { return empty() ? nullptr : &element_of(*end_.previous_); }
    bool empty() const { return end_.next_ == &end_; }

    // Removes all elements. They are not destroyed.
    void clear() {
        while (!empty()) end_.next_->unlink();
    }

private:
    static Link& link_of(T& element) { return element; }
    static T& element_of(Link& link) { return static_cast<T&>(link); }

    static void insert(Link& position, T& element) {
        Link& link = link_of(element);
        if (&position == &link) return;  // It is already there.
        link.unlink();
        link.insert_before(position);
    }

    // Is before the first and behind the last element, so there are no special cases.
    mutable Link end_;
};
