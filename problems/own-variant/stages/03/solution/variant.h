#pragma once
#include <algorithm>
#include <cstddef>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace detail {

// The position of T in the list
template <class T, class... Types>
constexpr std::size_t index_of() {
    constexpr bool same[] = {std::is_same_v<T, Types>...};
    std::size_t i = 0;
    while (!same[i]) ++i;
    return i;
}

template <class T, class... Types>
inline constexpr bool is_one_of = (std::is_same_v<T, Types> || ...);

}  // namespace detail

// All types are different.
template <class... Types>
class Variant {
    using First = std::tuple_element_t<0, std::tuple<Types...>>;

public:
    Variant() { create<First>(); }

    template <class T>
        requires detail::is_one_of<std::remove_cvref_t<T>, Types...>
    Variant(T&& value) {
        create<std::remove_cvref_t<T>>(std::forward<T>(value));
    }

    ~Variant() { destroy(); }

    Variant(const Variant& other) {
        other.with_value([&]<class T>(const T& value) { create<T>(value); });
    }

    Variant(Variant&& other) noexcept((std::is_nothrow_move_constructible_v<Types> && ...)) {
        other.with_value([&]<class T>(T& value) { create<T>(std::move(value)); });
    }

    Variant& operator=(const Variant& other) {
        if (index_ == other.index_)
            other.with_value([&]<class T>(const T& value) { as<T>() = value; });
        else
            *this = Variant(other);  // If copying throws, nothing has changed yet.
        return *this;
    }

    Variant& operator=(Variant&& other) noexcept(
        ((std::is_nothrow_move_constructible_v<Types> && std::is_nothrow_move_assignable_v<Types>) && ...)) {
        other.with_value([&]<class T>(T& value) {
            if (index_ == other.index_)
                as<T>() = std::move(value);
            else
                emplace<T>(std::move(value));
        });
        return *this;
    }

    // Which of the types is inside, beginning with 0
    std::size_t index() const { return index_; }

    // Destroys the old value and creates a new one.
    template <class T, class... Args>
        requires detail::is_one_of<T, Types...>
    T& emplace(Args&&... args) {
        if constexpr (std::is_nothrow_constructible_v<T, Args...>) {
            destroy();
            create<T>(std::forward<Args>(args)...);
        } else {
            // Create it first. If this throws, the old value is still there.
            T value(std::forward<Args>(args)...);
            destroy();
            create<T>(std::move(value));
        }
        return as<T>();
    }

    // The value, if this is the right type
    template <class T>
    T& as() {
        return *std::launder(reinterpret_cast<T*>(storage_));
    }
    template <class T>
    const T& as() const {
        return *std::launder(reinterpret_cast<const T*>(storage_));
    }

    // Calls function with the value in its real type.
    template <class F>
    void with_value(F&& function) {
        static_cast<void>(((index_ == detail::index_of<Types, Types...>() ? (static_cast<void>(function(as<Types>())), true) : false) || ...));
    }
    template <class F>
    void with_value(F&& function) const {
        static_cast<void>(((index_ == detail::index_of<Types, Types...>() ? (static_cast<void>(function(as<Types>())), true) : false) || ...));
    }

private:
    template <class T, class... Args>
    void create(Args&&... args) {
        ::new (static_cast<void*>(storage_)) T(std::forward<Args>(args)...);
        index_ = detail::index_of<T, Types...>();
    }

    void destroy() {
        with_value([]<class T>(T& value) { value.~T(); });
    }

    alignas(Types...) std::byte storage_[std::max({sizeof(Types)...})];
    std::size_t index_ = 0;
};

template <class T, class... Types>
bool holds(const Variant<Types...>& variant) {
    static_assert(detail::is_one_of<T, Types...>);
    return variant.index() == detail::index_of<T, Types...>();
}

// The address of the value, or nullptr if another type is inside
template <class T, class... Types>
T* get_if(Variant<Types...>& variant) {
    return holds<T>(variant) ? &variant.template as<T>() : nullptr;
}
template <class T, class... Types>
const T* get_if(const Variant<Types...>& variant) {
    return holds<T>(variant) ? &variant.template as<T>() : nullptr;
}

// The value. Throws std::bad_variant_access if another type is inside.
template <class T, class... Types>
T& get(Variant<Types...>& variant) {
    if (T* value = get_if<T>(variant)) return *value;
    throw std::bad_variant_access();
}
template <class T, class... Types>
const T& get(const Variant<Types...>& variant) {
    if (const T* value = get_if<T>(variant)) return *value;
    throw std::bad_variant_access();
}

namespace detail {

template <class Result, class T, class F, class V>
Result call_with(F& function, V& variant) {
    return std::forward<F>(function)(variant.template as<T>());
}

template <class F, class V, class... Types>
decltype(auto) visit(F& function, V& variant, const Variant<Types...>*) {
    using Result = std::common_type_t<std::invoke_result_t<F, decltype(variant.template as<Types>())>...>;
    // One entry for each type, so the right one is found at once.
    static constexpr Result (*kCalls[])(F&, V&) = {&call_with<Result, Types, F, V>...};
    return kCalls[variant.index()](function, variant);
}

}  // namespace detail

// Calls function with the value, in its real type.
template <class F, class... Types>
decltype(auto) visit(F&& function, Variant<Types...>& variant) {
    return detail::visit(function, variant, &variant);
}
template <class F, class... Types>
decltype(auto) visit(F&& function, const Variant<Types...>& variant) {
    return detail::visit(function, variant, &variant);
}

// Puts several lambdas into one object.
template <class... Functions>
struct Overloaded : Functions... {
    using Functions::operator()...;
};
template <class... Functions>
Overloaded(Functions...) -> Overloaded<Functions...>;
