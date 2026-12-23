#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

class BlockPool {
public:
    // block_count blocks with block_size bytes each
    BlockPool(std::size_t block_size, std::size_t block_count)
        : stride_(stride_for(block_size)), count_(block_count), free_count_(block_count),
          memory_(static_cast<std::byte*>(::operator new(stride_* block_count))) {}

    ~BlockPool() { ::operator delete(memory_); }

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
        if (used_ == count_) return nullptr;
        --free_count_;
        return memory_ + stride_ * used_++;
    }

    void deallocate(void* block) {
        if (block == nullptr) return;
        free_ = ::new (block) Node{free_};
        ++free_count_;
    }

    std::size_t free_count() const { return free_count_; }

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

    std::size_t stride_;
    std::size_t count_;
    std::size_t free_count_;
    std::size_t used_ = 0;  // blocks that were handed out at least once
    std::byte* memory_;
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

    explicit ObjectPool(std::size_t count) : blocks_(sizeof(T), count) {}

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
