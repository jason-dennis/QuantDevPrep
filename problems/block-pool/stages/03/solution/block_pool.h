#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <new>
#include <utility>
#include <vector>

class BlockPool {
public:
    // block_count blocks with block_size bytes each
    BlockPool(std::size_t block_size, std::size_t block_count, bool can_grow = false)
        : stride_(stride_for(block_size)), can_grow_(can_grow) {
        add_chunk(block_count);
    }

    ~BlockPool() {
        for (std::byte* chunk : chunks_) ::operator delete(chunk);
    }

    BlockPool(const BlockPool&) = delete;
    BlockPool& operator=(const BlockPool&) = delete;

    // A free block, or nullptr if there is none
    void* allocate() {
        if (free_ != nullptr) {
            Node* node = free_;
            free_ = node->next;
            --free_count_;
            return node;
        }
        if (fresh_ == fresh_end_) {
            if (!can_grow_) return nullptr;
            add_chunk(std::max<std::size_t>(1, capacity_));  // doubles the pool
        }
        --free_count_;
        void* block = fresh_;
        fresh_ += stride_;
        return block;
    }

    void deallocate(void* block) {
        if (block == nullptr) return;
        free_ = ::new (block) Node{free_};
        ++free_count_;
    }

    std::size_t free_count() const { return free_count_; }

    std::size_t capacity() const { return capacity_; }

private:
    // A free block contains the address of the next free block.
    struct Node {
        Node* next;
    };

    static std::size_t stride_for(std::size_t size) {
        constexpr std::size_t kAlign = alignof(std::max_align_t);
        size = std::max(size, sizeof(Node));
        return (size + kAlign - 1) / kAlign * kAlign;
    }

    void add_chunk(std::size_t count) {
        chunks_.reserve(chunks_.size() + 1);  // so that push_back cannot fail
        fresh_ = static_cast<std::byte*>(::operator new(stride_ * count));
        chunks_.push_back(fresh_);
        fresh_end_ = fresh_ + stride_ * count;
        capacity_ += count;
        free_count_ += count;
    }

    std::size_t stride_;
    bool can_grow_;
    std::size_t capacity_ = 0;
    std::size_t free_count_ = 0;
    std::byte* fresh_ = nullptr;  // blocks of the newest chunk that were never handed out
    std::byte* fresh_end_ = nullptr;
    std::vector<std::byte*> chunks_;
    Node* free_ = nullptr;
};

template <class T>
class ObjectPool {
    static_assert(alignof(T) <= alignof(std::max_align_t));

public:
    // Destroys the object and gives its block back.
    class Deleter {
    public:
        Deleter() = default;
        explicit Deleter(BlockPool* pool) : pool_(pool) {}

        void operator()(T* object) const {
            object->~T();
            pool_->deallocate(object);
        }

    private:
        BlockPool* pool_ = nullptr;
    };
    using Pointer = std::unique_ptr<T, Deleter>;

    explicit ObjectPool(std::size_t count, bool can_grow = false) : blocks_(sizeof(T), count, can_grow) {}

    // A new object, or an empty pointer if the pool is full
    template <class... Args>
    Pointer create(Args&&... args) {
        void* block = blocks_.allocate();
        if (block == nullptr) return Pointer(nullptr, Deleter(&blocks_));
        try {
            return Pointer(::new (block) T(std::forward<Args>(args)...), Deleter(&blocks_));
        } catch (...) {
            blocks_.deallocate(block);
            throw;
        }
    }

    std::size_t free_count() const { return blocks_.free_count(); }

private:
    BlockPool blocks_;
};
