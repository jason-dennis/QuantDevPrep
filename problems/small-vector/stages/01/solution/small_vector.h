#pragma once
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template <class T, std::size_t N>
class SmallVector {
    static_assert(N > 0);

public:
    SmallVector() = default;
    SmallVector(const SmallVector&) = delete;
    SmallVector& operator=(const SmallVector&) = delete;

    ~SmallVector() {
        clear();
        free_heap();
    }

    void push_back(const T& value) { append(value); }
    void push_back(T&& value) { append(std::move(value)); }

    void pop_back() {
        --size_;
        std::destroy_at(data_ + size_);
    }

    void clear() {
        while (size_ > 0) pop_back();
    }

    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool is_inline() const { return data_ == inline_data(); }

private:
    T* inline_data() { return reinterpret_cast<T*>(storage_); }
    const T* inline_data() const { return reinterpret_cast<const T*>(storage_); }

    static T* allocate(std::size_t count) { return std::allocator<T>().allocate(count); }

    void free_heap() {
        if (is_inline()) return;
        std::allocator<T>().deallocate(data_, capacity_);
        data_ = inline_data();
        capacity_ = N;
    }

    // Moves all elements into new memory and frees the old memory.
    void move_to(T* memory, std::size_t count) {
        try {
            // Copies if moving could throw, so that a failure changes nothing.
            if constexpr (std::is_nothrow_move_constructible_v<T> || !std::is_copy_constructible_v<T>)
                std::uninitialized_move(begin(), end(), memory);
            else
                std::uninitialized_copy(begin(), end(), memory);
        } catch (...) {
            std::allocator<T>().deallocate(memory, count);
            throw;
        }
        std::destroy(begin(), end());
        free_heap();
        data_ = memory;
        capacity_ = count;
    }

    template <class U>
    void append(U&& value) {
        if (size_ < capacity_) {
            std::construct_at(data_ + size_, std::forward<U>(value));
        } else {
            // Build the new element before the old ones move. The value can be
            // one of them, as in v.push_back(v[0]).
            const std::size_t count = capacity_ * 2;
            T* memory = allocate(count);
            try {
                std::construct_at(memory + size_, std::forward<U>(value));
            } catch (...) {
                std::allocator<T>().deallocate(memory, count);
                throw;
            }
            struct Guard {
                T* added;
                ~Guard() {
                    if (added) std::destroy_at(added);
                }
            } guard{memory + size_};
            move_to(memory, count);
            guard.added = nullptr;
        }
        ++size_;
    }

    alignas(T) std::byte storage_[N * sizeof(T)];
    T* data_ = inline_data();
    std::size_t size_ = 0;
    std::size_t capacity_ = N;
};
