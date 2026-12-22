#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

class FrameReader {
public:
    using Handler = std::function<void(std::string_view)>;

    explicit FrameReader(Handler on_message) : on_message_(std::move(on_message)) {}

    void feed(std::string_view bytes) {
        // First complete the message that we already have the beginning of.
        while (!partial_.empty()) {
            const std::size_t wanted =
                partial_.size() < kHeader ? kHeader : kHeader + length_at(partial_);
            const std::size_t missing = wanted - partial_.size();
            const std::size_t taken = std::min(missing, bytes.size());
            partial_.append(bytes.substr(0, taken));
            bytes.remove_prefix(taken);
            if (taken < missing) return;
            if (partial_.size() == kHeader + length_at(partial_)) {
                on_message_(std::string_view(partial_).substr(kHeader));
                partial_.clear();
            }
        }
        // Everything else can be used where it is.
        while (bytes.size() >= kHeader) {
            const std::size_t length = length_at(bytes);
            if (bytes.size() < kHeader + length) break;
            const std::string_view message = bytes.substr(kHeader, length);
            bytes.remove_prefix(kHeader + length);
            on_message_(message);
        }
        partial_.assign(bytes);
    }

private:
    static constexpr std::size_t kHeader = 2;

    static std::size_t length_at(std::string_view bytes) {
        return static_cast<std::size_t>(static_cast<unsigned char>(bytes[0])) << 8 |
               static_cast<unsigned char>(bytes[1]);
    }

    Handler on_message_;
    std::string partial_;  // the beginning of a message, with its header
};
