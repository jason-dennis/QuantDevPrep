#pragma once
#include <atomic>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

namespace detail {

// Exists once for each object, no matter how many pointers there are.
class Control {
public:
    virtual ~Control() = default;

    // Whoever copies a pointer already has one, so nothing has to be ordered.
    void add_owner() { owners_.fetch_add(1, std::memory_order_relaxed); }
    long owners() const { return owners_.load(std::memory_order_relaxed); }

    // Only if the object is still alive
    bool try_add_owner() {
        long count = owners_.load(std::memory_order_relaxed);
        while (count > 0)
            if (owners_.compare_exchange_weak(count, count + 1, std::memory_order_acq_rel, std::memory_order_relaxed))
                return true;
        return false;
    }

    // The last owner must see everything that the others did with the object.
    void remove_owner() {
        if (owners_.fetch_sub(1, std::memory_order_acq_rel) > 1) return;
        destroy_object();
        remove_watcher();
    }

    void add_watcher() { watchers_.fetch_add(1, std::memory_order_relaxed); }

    void remove_watcher() {
        if (watchers_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete this;
    }

private:
    virtual void destroy_object() = 0;

    std::atomic<long> owners_ = 1;
    std::atomic<long> watchers_ = 1;  // all owners together count as one watcher
};

// For an object that was created with new
template <class T>
class SeparateControl : public Control {
public:
    explicit SeparateControl(T* object) : object_(object) {}

private:
    void destroy_object() override { delete object_; }

    T* object_;
};

// Has the object inside.
template <class T>
class CombinedControl : public Control {
public:
    template <class... Args>
    explicit CombinedControl(Args&&... args) {
        ::new (static_cast<void*>(storage_)) T(std::forward<Args>(args)...);
    }

    T* object() { return std::launder(reinterpret_cast<T*>(storage_)); }

private:
    void destroy_object() override { object()->~T(); }

    alignas(T) std::byte storage_[sizeof(T)];
};

}  // namespace detail

template <class T>
class WeakPtr;

template <class T>
class SharedPtr {
public:
    SharedPtr() = default;

    // Takes over the object at this address.
    template <class U>
        requires std::is_convertible_v<U*, T*>
    explicit SharedPtr(U* object) : object_(object) {
        if (!object) return;
        try {
            // Remembers U, so the right destructor is called even without a virtual one.
            control_ = new detail::SeparateControl<U>(object);
        } catch (...) {
            delete object;
            throw;
        }
    }

    ~SharedPtr() {
        if (control_) control_->remove_owner();
    }

    SharedPtr(const SharedPtr& other) : object_(other.object_), control_(other.control_) {
        if (control_) control_->add_owner();
    }

    SharedPtr(SharedPtr&& other) noexcept
        : object_(std::exchange(other.object_, nullptr)), control_(std::exchange(other.control_, nullptr)) {}

    template <class U>
        requires std::is_convertible_v<U*, T*>
    SharedPtr(const SharedPtr<U>& other) : object_(other.object_), control_(other.control_) {
        if (control_) control_->add_owner();
    }

    // The parameter is a copy or was moved. Its destructor removes the old owner.
    SharedPtr& operator=(SharedPtr other) noexcept {
        std::swap(object_, other.object_);
        std::swap(control_, other.control_);
        return *this;
    }

    T* get() const { return object_; }
    T& operator*() const { return *object_; }
    T* operator->() const { return object_; }
    explicit operator bool() const { return object_ != nullptr; }

    // How many pointers own the object now
    long use_count() const { return control_ ? control_->owners() : 0; }

    // Makes this pointer empty.
    void reset() { *this = SharedPtr(); }

private:
    template <class U>
    friend class SharedPtr;
    template <class U>
    friend class WeakPtr;
    template <class U, class... Args>
    friend SharedPtr<U> make_shared_ptr(Args&&... args);

    // The owner has already been counted.
    SharedPtr(T* object, detail::Control* control) : object_(object), control_(control) {}

    T* object_ = nullptr;
    detail::Control* control_ = nullptr;
};

template <class T>
class WeakPtr {
public:
    WeakPtr() = default;

    WeakPtr(const SharedPtr<T>& owner) : object_(owner.object_), control_(owner.control_) {
        if (control_) control_->add_watcher();
    }

    ~WeakPtr() {
        if (control_) control_->remove_watcher();
    }

    WeakPtr(const WeakPtr& other) : object_(other.object_), control_(other.control_) {
        if (control_) control_->add_watcher();
    }

    WeakPtr(WeakPtr&& other) noexcept
        : object_(std::exchange(other.object_, nullptr)), control_(std::exchange(other.control_, nullptr)) {}

    WeakPtr& operator=(WeakPtr other) noexcept {
        std::swap(object_, other.object_);
        std::swap(control_, other.control_);
        return *this;
    }

    // Whether the object is gone
    bool expired() const { return !control_ || control_->owners() == 0; }

    // An owner, or an empty pointer if the object is gone
    SharedPtr<T> lock() const {
        if (!control_ || !control_->try_add_owner()) return SharedPtr<T>();
        return SharedPtr<T>(object_, control_);
    }

private:
    T* object_ = nullptr;
    detail::Control* control_ = nullptr;
};

template <class T, class... Args>
SharedPtr<T> make_shared_ptr(Args&&... args) {
    auto* control = new detail::CombinedControl<T>(std::forward<Args>(args)...);
    return SharedPtr<T>(control->object(), control);
}
