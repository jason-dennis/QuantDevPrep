# The story

A data center has buildings, each building has rooms, each room has racks, and each rack has machines. This is a tree, and every part of it is a node with a number. On the wall of the office, there is a screen for this tree.

If everything is fine, the screen is empty. If a node has an alarm, people want to see three things:

- the node itself,
- its siblings, because they often have the same problem. Siblings are the nodes with the same parent.
- all its ancestors, so that everybody knows where it is. These are its parent, the parent of its parent, and so on up to the root.

# What to build

- `AlarmTree(parents)` builds the tree. The nodes have the numbers 0, 1, 2 and so on, and `parents[i]` is the number of the parent of node `i`. Node 0 is the root, and its parent is -1. Every other node has a parent with a smaller number than its own. At the beginning, no node has an alarm.
- `raise(node)` starts an alarm at this node. It returns `true` if the node had no alarm before. If it already has one, nothing changes, and the result is `false`.
- `clear(node)` ends the alarm at this node. It returns `true` if the node had one. Otherwise nothing changes, and the result is `false`.
- `shown()` returns the numbers of all nodes on the screen, in the order from top to bottom.

# The rules

- There can be many alarms at the same time. A node is shown if at least one alarm needs it, as the node itself, as a sibling or as an ancestor.
- So after `clear`, a node stays on the screen if another alarm still needs it.
- Without any alarm, nothing is shown, not even the root.
- The order on the screen: a node comes directly before all of its shown descendants, and siblings are ordered by their number.
- `node` is always a valid number.

# Example

The tree is `{-1, 0, 0, 1, 1, 2}`:

```
0
  1
    3
    4
  2
    5
```

```
shown()    -> {}
raise(4)   -> true
shown()    -> {0, 1, 3, 4}
raise(1)   -> true
shown()    -> {0, 1, 3, 4, 2}
clear(4)   -> true
shown()    -> {0, 1, 2}
clear(4)   -> false
```

After the first alarm, node 2 is not shown. It is a sibling of 1, but 1 has no alarm itself, it is only an ancestor. Later, 1 has its own alarm, so its sibling 2 appears.

# What I will ask

- Why is it wrong to simply hide a node when its alarm is over?
- What did you decide to store, and what do you calculate in `shown`?
