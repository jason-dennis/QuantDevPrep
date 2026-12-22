# The story

The data center has grown to 200,000 nodes, and the screen is drawn many times per second. Usually only a few nodes have an alarm, so most of the tree is closed. It makes no sense to look at all of it every time.

# What to build

The methods and their results are exactly the same as in stage 1. Only the time matters now:

- `shown()` needs time for the nodes that are on the screen, and not for the rest. For example, if a node with 100,000 children is shown, but only one child is, do not look at the other children.
- `raise(node)` and `clear(node)` do not look at all siblings. A rack can have 200,000 machines.
- `raise(node)` and `clear(node)` go up in the tree only as far as something changes there. If there is already another alarm below an ancestor, this ancestor and everything above it is already open.

# The rules

- The tree can have any shape. It can be one long chain with 200,000 levels, so a recursive function runs out of stack.
- The tests make hundreds of thousands of calls. A solution that looks at all nodes, all siblings or all ancestors every time is stopped after 10 seconds.

# Example

Node 0 has 100,000 children, and each of them has exactly one child. One of these last nodes has an alarm. Then `shown()` returns 3 nodes: the root, one of its children, and the node with the alarm. This has to be fast, although the root has 100,000 children.

# What I will ask

- What does one alarm cost now in the best case and in the worst case?
- Where would a recursive function get into trouble here?
