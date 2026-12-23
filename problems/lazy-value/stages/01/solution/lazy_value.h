#pragma once
#include <optional>
#include <utility>

template <class T, class Create>
class LazyValue {
public:
    // create() returns the value. It is called when the value is needed for the first time.
    explicit LazyValue(Create create) : create_(std::move(create)) {}

    LazyValue(const LazyValue&) = delete;
    LazyValue& operator=(const LazyValue&) = delete;

    T& get() {
        if (!value_) value_.emplace(create_());
        return *value_;
    }

    bool is_created() const { return value_.has_value(); }

private:
    Create create_;
    std::optional<T> value_;
};
