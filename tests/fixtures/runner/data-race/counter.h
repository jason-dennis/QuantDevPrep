#pragma once
struct Counter {
    int value = 0;
    __attribute__((noinline)) void add() {
        ++value;
    }
};
