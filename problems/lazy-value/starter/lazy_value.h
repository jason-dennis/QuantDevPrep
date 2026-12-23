#pragma once
#include <stdexcept>

template <class T, class Create>
class LazyValue {
public:
    // create() returns the value. It is called when the value is needed for the first time.
    explicit LazyValue(Create create) { (void)create; }

    LazyValue(const LazyValue&) = delete;
    LazyValue& operator=(const LazyValue&) = delete;

    T& get() { throw std::logic_error("not written yet"); }

    bool is_created() const { return false; }
};
