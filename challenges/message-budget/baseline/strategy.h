#pragma once
#include <deque>
#include <unordered_set>

#include "market.h"

// Who comes first is sent first. Orders that nobody wants any more are left out.
class Strategy {
public:
    void on_request(const Request& request, int) {
        if (request.kind == Kind::Cancel && unsent_.erase(request.order) > 0) return;
        waiting_.push_back(request);
        if (request.kind == Kind::New) unsent_.insert(request.id);
    }

    int next(int, int) {
        while (!waiting_.empty()) {
            const Request request = waiting_.front();
            waiting_.pop_front();
            if (request.kind == Kind::New && unsent_.erase(request.id) == 0) continue;
            return request.id;
        }
        return kNothing;
    }

private:
    std::deque<Request> waiting_;
    std::unordered_set<int> unsent_;
};
