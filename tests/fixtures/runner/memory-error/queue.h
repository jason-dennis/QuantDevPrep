#pragma once
#include <list>

struct Queue {
    std::list<int> items;
    __attribute__((noinline)) int pop() {
        const int& first = items.front();
        items.pop_front();
        return first;
    }
};
