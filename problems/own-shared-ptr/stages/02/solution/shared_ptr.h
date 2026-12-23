#pragma once
#include <type_traits>
#include <utility>

namespace detail {

// Exists once for each object, no matter how many pointers there are.
class Control {
public:
    virtual ~Control() = default;

    void add_owner() { ++owners_; }
    long owners() const { return owners_; }

    void remove_owner() {
        if (--owners_ > 0) return;
        destroy_object();
        remove_watcher();
    }

    void add_watcher() { ++watchers_; }

    void remove_watcher() {
        if (--watchers_ == 0) delete this;
    }

private:
    virtual void destroy_object() = 0;

    long owners_ = 1;
    long watchers_ = 1;  // all owners together count as one watcher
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
        if (expired()) return SharedPtr<T>();
        control_->add_owner();
        return SharedPtr<T>(object_, control_);
    }

private:
    T* object_ = nullptr;
    detail::Control* control_ = nullptr;
};
