#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

#include "storage.h"

using Seconds = std::int64_t;

class RecentEvents {
public:
    explicit RecentEvents(Storage& storage) : storage_(storage) {}

    void record(Seconds now, std::string_view message) {
        remove_old_files(now);
        const std::int64_t file = now / kSecondsPerFile;
        if (files_.empty() || files_.back() != file) {
            files_.push_back(file);
            file_size_ = 0;
        }
        Second& s = second(now);
        if (s.count == 0) s.begin = s.end = file_size_;
        std::string bytes;
        add_with_length(bytes, message);
        storage_.append(file, bytes);
        file_size_ += bytes.size();
        ++s.count;
        s.end = file_size_;
    }

    std::size_t count(Seconds now) {
        remove_old_files(now);
        std::size_t sum = 0;
        for (const Second& s : seconds_)
            if (s.time > now - kWindow && s.time <= now) sum += s.count;
        return sum;
    }

    // The messages of exactly this second
    std::vector<std::string> messages(Seconds now, Seconds time) {
        remove_old_files(now);
        std::vector<std::string> result;
        if (time < 0 || time <= now - kWindow || time > now) return result;
        const Second& s = seconds_[slot(time)];
        if (s.time != time || s.count == 0) return result;
        const std::string bytes = storage_.read(time / kSecondsPerFile, s.begin, s.end - s.begin);
        result.reserve(s.count);
        for (std::size_t at = 0; at < bytes.size();) {
            const std::size_t length = length_at(bytes, at);
            result.push_back(bytes.substr(at + kHeader, length));
            at += kHeader + length;
        }
        return result;
    }

private:
    static constexpr Seconds kWindow = 300;

    struct Second {
        Seconds time = -1;
        std::size_t count = 0;
        // Where its messages are in the file
        std::size_t begin = 0;
        std::size_t end = 0;
    };

    static std::size_t slot(Seconds time) { return static_cast<std::size_t>(time % kWindow); }

    // The entry for this second. An older one in the same place is out of date.
    Second& second(Seconds time) {
        Second& s = seconds_[slot(time)];
        if (s.time != time) {
            s = Second{};
            s.time = time;
        }
        return s;
    }

    // Not one file per second, because there would be too many of them.
    static constexpr Seconds kSecondsPerFile = 30;
    static constexpr std::size_t kHeader = 4;

    void remove_old_files(Seconds now) {
        // The last second of the file is out of the window.
        while (!files_.empty() && (files_.front() + 1) * kSecondsPerFile - 1 <= now - kWindow) {
            storage_.remove(files_.front());
            files_.pop_front();
        }
    }

    static void add_with_length(std::string& out, std::string_view message) {
        for (int shift = 0; shift < 32; shift += 8) out += static_cast<char>(message.size() >> shift & 255);
        out += message;
    }

    static std::size_t length_at(const std::string& bytes, std::size_t at) {
        std::size_t length = 0;
        for (std::size_t i = 0; i < kHeader; ++i)
            length |= static_cast<std::size_t>(static_cast<unsigned char>(bytes[at + i])) << (8 * i);
        return length;
    }

    std::array<Second, static_cast<std::size_t>(kWindow)> seconds_{};
    Storage& storage_;
    std::deque<std::int64_t> files_;  // the oldest one first
    std::size_t file_size_ = 0;       // of the newest file
};
