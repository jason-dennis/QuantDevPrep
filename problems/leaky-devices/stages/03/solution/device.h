#pragma once
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "device_api.h"

// Opens a device in the constructor and closes it in the destructor.
class Device {
public:
    explicit Device(const std::string& name) : number_(device::open(name)) {
        if (number_ == kNone) throw std::runtime_error("cannot open " + name);
    }

    ~Device() { close(); }

    Device(Device&& other) noexcept : number_(std::exchange(other.number_, kNone)) {}

    Device& operator=(Device&& other) noexcept {
        if (this != &other) {
            close();
            number_ = std::exchange(other.number_, kNone);
        }
        return *this;
    }

    // Throws std::runtime_error if it does not work.
    void write(const std::string& text) {
        // The device stays open. The destructor will close it.
        if (!device::write(number_, text)) throw std::runtime_error("cannot write " + text);
    }

    // Closes the device now. After that, is_open() is false.
    void close() {
        if (number_ != kNone) device::close(std::exchange(number_, kNone));
    }

    bool is_open() const { return number_ != kNone; }
    int number() const { return number_; }

private:
    static constexpr int kNone = -1;  // 0 is a normal device

    int number_;
};

// Calls a function at the end of the block, no matter how the block ends.
template <class Function>
class [[nodiscard]] AtExit {
public:
    explicit AtExit(Function function) : function_(std::move(function)) {}

    AtExit(const AtExit&) = delete;
    AtExit& operator=(const AtExit&) = delete;

    ~AtExit() {
        if (active_) function_();
    }

    // The function will not be called any more.
    void cancel() { active_ = false; }

private:
    Function function_;
    bool active_ = true;
};

// Writes all texts to both devices.
inline void write_twice(const std::string& first, const std::string& second, const std::vector<std::string>& texts) {
    // Each device closes itself, also if something throws in the next line.
    Device a(first);
    Device b(second);
    for (const std::string& text : texts) {
        a.write(text);
        b.write(text);
    }
}

// Opens all devices, or none of them if one does not work.
inline std::vector<Device> open_all(const std::vector<std::string>& names) {
    std::vector<Device> devices;
    devices.reserve(names.size());
    for (const std::string& name : names) devices.emplace_back(name);
    return devices;
}

// The same as open_all, but for programs that use the numbers directly.
inline std::vector<int> open_all_numbers(const std::vector<std::string>& names) {
    std::vector<int> numbers;
    numbers.reserve(names.size());  // so that push_back cannot throw
    AtExit close_all([&] {
        for (const int number : numbers) device::close(number);
    });
    for (const std::string& name : names) {
        const int number = device::open(name);
        if (number == -1) throw std::runtime_error("cannot open " + name);
        numbers.push_back(number);
    }
    close_all.cancel();
    return numbers;
}
