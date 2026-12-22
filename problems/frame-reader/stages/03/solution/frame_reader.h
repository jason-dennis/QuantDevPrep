#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

class FrameReader {
public:
    using Handler = std::function<void(std::string_view)>;

    explicit FrameReader(Handler on_message, std::size_t max_length = 65'535)
        : on_message_(std::move(on_message)), max_length_(max_length) {
        partial_.reserve(kHeader + max_length);
    }

    bool feed(std::string_view bytes) {
        const std::uint64_t session = session_;
        // First complete the message that we already have the beginning of.
        while (!partial_.empty()) {
            const std::size_t wanted =
                partial_.size() < kHeader ? kHeader : kHeader + length_at(partial_);
            const std::size_t missing = wanted - partial_.size();
            const std::size_t taken = std::min(missing, bytes.size());
            partial_.append(bytes.substr(0, taken));
            bytes.remove_prefix(taken);
            if (taken < missing) return true;
            if (partial_.size() == kHeader && length_at(partial_) > max_length_) return fail();
            if (partial_.size() == kHeader + length_at(partial_)) {
                // The handler may call reset, so its view must not point into partial_.
                // Both buffers keep their memory.
                partial_.swap(current_);
                partial_.clear();
                on_message_(std::string_view(current_).substr(kHeader));
                if (session != session_) return true;
            }
        }
        // Everything else can be used where it is.
        if (failed_) return false;
        while (bytes.size() >= kHeader) {
            const std::size_t length = length_at(bytes);
            if (length > max_length_) return fail();
            if (bytes.size() < kHeader + length) break;
            const std::string_view message = bytes.substr(kHeader, length);
            bytes.remove_prefix(kHeader + length);
            on_message_(message);
            if (session != session_) return true;
        }
        partial_.assign(bytes);
        return true;
    }

    void reset() {
        ++session_;
        failed_ = false;
        partial_.clear();
    }

private:
    static constexpr std::size_t kHeader = 2;

    static std::size_t length_at(std::string_view bytes) {
        return static_cast<std::size_t>(static_cast<unsigned char>(bytes[0])) << 8 |
               static_cast<unsigned char>(bytes[1]);
    }

    bool fail() {
        failed_ = true;
        partial_.clear();
        return false;
    }

    Handler on_message_;
    std::string partial_;  // the beginning of a message, with its header
    std::string current_;  // the message that the handler is looking at
    std::size_t max_length_;
    std::uint64_t session_ = 0;  // changes with every reset
    bool failed_ = false;
};
