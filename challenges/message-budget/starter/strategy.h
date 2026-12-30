#pragma once
#include "market.h"

class Strategy {
public:
    // A new request has arrived.
    void on_request(const Request& request, int now) {
        (void)request;
        (void)now;
    }

    // The id of the request that is sent now, or kNothing. free: how many messages are allowed at this moment
    int next(int now, int free) {
        (void)now;
        (void)free;
        return kNothing;
    }
};
