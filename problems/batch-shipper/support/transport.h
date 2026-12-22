#pragma once
#include <string>
#include <vector>

// The connection to the server. It is not safe for several threads:
// never call send while another call of send is still running.
class Transport {
public:
    virtual ~Transport() = default;
    virtual void send(const std::vector<std::string>& lines) = 0;
};
