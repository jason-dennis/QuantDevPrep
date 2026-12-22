#pragma once
#include <cstddef>
#include <functional>
#include <string_view>
#include <utility>

class FrameReader {
public:
    using Handler = std::function<void(std::string_view)>;

    explicit FrameReader(Handler on_message) : on_message_(std::move(on_message)) {}

    void feed(std::string_view bytes) {
        while (bytes.size() >= kHeader) {
            const std::size_t length = length_at(bytes);
            const std::string_view message = bytes.substr(kHeader, length);
            bytes.remove_prefix(kHeader + length);
            on_message_(message);
        }
    }

private:
    static constexpr std::size_t kHeader = 2;

    static std::size_t length_at(std::string_view bytes) {
        return static_cast<std::size_t>(static_cast<unsigned char>(bytes[0])) << 8 |
               static_cast<unsigned char>(bytes[1]);
    }

    Handler on_message_;
};
