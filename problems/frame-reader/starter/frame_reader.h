#pragma once
#include <functional>
#include <string_view>

class FrameReader {
public:
    // Called for every message. The view is only valid during the call.
    using Handler = std::function<void(std::string_view)>;

    // on_message: the function that gets the messages
    explicit FrameReader(Handler on_message) { (void)on_message; }

    // bytes: the next bytes from the network
    void feed(std::string_view bytes) { (void)bytes; }
};
