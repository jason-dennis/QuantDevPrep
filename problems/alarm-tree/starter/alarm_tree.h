#pragma once
#include <vector>

class AlarmTree {
public:
    // parents[i] is the parent of node i. Node 0 is the root, with parent -1.
    explicit AlarmTree(std::vector<int> parents) { (void)parents; }

    // Starts an alarm. Returns true if the node had none before.
    bool raise(int node) {
        (void)node;
        return false;
    }

    // Ends an alarm. Returns true if the node had one before.
    bool clear(int node) {
        (void)node;
        return false;
    }

    // The nodes on the screen, from top to bottom
    std::vector<int> shown() const { return {}; }
};
