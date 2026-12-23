#pragma once
#include <cstddef>
#include <type_traits>
#include <variant>

template <class... Types>
class Variant {
public:
    Variant() = default;

    template <class T>
    Variant(T&& value) {
        (void)value;
    }

    Variant(const Variant&) = delete;
    Variant& operator=(const Variant&) = delete;

    // Which of the types is inside, beginning with 0
    std::size_t index() const { return 0; }

    // Destroys the old value and creates a new one.
    template <class T, class... Args>
    T& emplace(Args&&...) {
        throw std::bad_variant_access();
    }
};

template <class T, class... Types>
bool holds(const Variant<Types...>& variant) {
    (void)variant;
    return false;
}

// The address of the value, or nullptr if another type is inside
template <class T, class... Types>
T* get_if(Variant<Types...>& variant) {
    (void)variant;
    return nullptr;
}
template <class T, class... Types>
const T* get_if(const Variant<Types...>& variant) {
    (void)variant;
    return nullptr;
}

// The value. Throws std::bad_variant_access if another type is inside.
template <class T, class... Types>
T& get(Variant<Types...>& variant) {
    (void)variant;
    throw std::bad_variant_access();
}
template <class T, class... Types>
const T& get(const Variant<Types...>& variant) {
    (void)variant;
    throw std::bad_variant_access();
}
