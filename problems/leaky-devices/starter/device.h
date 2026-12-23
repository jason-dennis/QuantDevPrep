#pragma once
#include <stdexcept>
#include <string>

#include "device_api.h"

// Opens a device in the constructor and closes it in the destructor.
class Device {
public:
    explicit Device(const std::string& name) {
        number_ = device::open(name);
        if (!number_) throw std::runtime_error("cannot open " + name);
    }

    ~Device() {
        if (number_) device::close(number_);
    }

    Device(Device&& other) noexcept : number_(other.number_) {}

    Device& operator=(Device&& other) noexcept {
        number_ = other.number_;
        other.number_ = 0;
        return *this;
    }

    // Throws std::runtime_error if it does not work.
    void write(const std::string& text) {
        if (!device::write(number_, text)) {
            device::close(number_);
            throw std::runtime_error("cannot write " + text);
        }
    }

    // Closes the device now. After that, is_open() is false.
    void close() { device::close(number_); }

    bool is_open() const { return number_; }
    int number() const { return number_; }

private:
    int number_ = 0;
};
