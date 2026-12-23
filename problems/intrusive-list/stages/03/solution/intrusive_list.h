#pragma once
#include <cstddef>
#include <iterator>
#include <type_traits>

struct DefaultTag {};

// Every element inherits from this class, once for each list that it can be in.
template <class Tag = DefaultTag>
class Link {
public:
    Link() = default;
    ~Link() { unlink(); }

    // The copy of an element is another element, so it is not in the list.
    Link(const Link&) {}
    Link& operator=(const Link&) { return *this; }

    // Whether the element is in a list now
    bool is_linked() const { return next_ != nullptr; }

private:
    template <class T, class ItsTag>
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
template <class T, class Tag = DefaultTag>
class IntrusiveList {
    using Link = ::Link<Tag>;

public:
    IntrusiveList() { end_.next_ = end_.previous_ = &end_; }

    ~IntrusiveList() {
        clear();
        end_.next_ = nullptr;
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

    template <bool kConst>
    class Iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<kConst, const T&, T&>;
        using pointer = std::conditional_t<kConst, const T*, T*>;

        Iterator() = default;
        // From iterator to const_iterator
        template <bool kOther>
            requires(kConst && !kOther)
        Iterator(const Iterator<kOther>& other) : link_(other.link_) {}

        reference operator*() const { return element_of(*link_); }
        pointer operator->() const { return &element_of(*link_); }

        Iterator& operator++() {
            link_ = link_->next_;
            return *this;
        }
        Iterator operator++(int) {
            const Iterator old = *this;
            ++*this;
            return old;
        }
        Iterator& operator--() {
            link_ = link_->previous_;
            return *this;
        }
        Iterator operator--(int) {
            const Iterator old = *this;
            --*this;
            return old;
        }

        bool operator==(const Iterator&) const = default;

    private:
        friend class IntrusiveList;
        template <bool>
        friend class Iterator;

        explicit Iterator(Link* link) : link_(link) {}

        Link* link_ = nullptr;
    };
    using iterator = Iterator<false>;
    using const_iterator = Iterator<true>;

    iterator begin() { return iterator(end_.next_); }
    iterator end() { return iterator(&end_); }
    const_iterator begin() const { return const_iterator(end_.next_); }
    const_iterator end() const { return const_iterator(const_cast<Link*>(&end_)); }

    // The iterator of an element that is in a list
    static iterator iterator_to(T& element) { return iterator(&link_of(element)); }

    // Puts the element before this position. Returns its iterator.
    iterator insert(iterator position, T& element) {
        insert(*position.link_, element);
        return iterator_to(element);
    }

    // Removes the element. Returns the position behind it.
    iterator erase(iterator position) {
        const iterator next = std::next(position);
        position.link_->unlink();
        return next;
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
