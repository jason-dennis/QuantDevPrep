# The story

There is a second screen in the hallway. It is so small that it only has room for a few levels of the tree. It should show the levels where the most is happening. But the node that somebody is working on has to be on one of them.

The level of a node is its distance from the root. The root is on level 0, its children are on level 1, their children are on level 2, and so on.

# What to build

Add two structs and one method:

```
struct Points {
    std::int64_t alarm;
    std::int64_t sibling;
    std::int64_t ancestor;
};

struct LevelWindow {
    int first_level;
    std::int64_t points;

    bool operator==(const LevelWindow&) const = default;
};

LevelWindow best_levels(
    int count, int node, const Points& points) const;
```

- `count` is the number of levels that fit on the small screen. It is at least 1.
- `node` is the node that somebody is working on. It does not need an alarm, and it does not have to be shown.
- `points` says how much a shown node is worth, see below. The numbers can be negative.
- In the result, `first_level` is the level closest to the root that the small screen shows, and `points` is the sum for all its levels.

# How many points does a node get?

Only nodes that `shown()` returns get points. Each of them gets points once, for the first case that fits:

- It has an alarm: `points.alarm`.
- One of its siblings has an alarm: `points.sibling`.
- Otherwise, it is an ancestor of an alarm: `points.ancestor`.

# Which levels win?

- Look at all groups of `count` levels that directly follow each other, that exist in the tree, and that contain the level of `node`.
- The group with the largest sum of points wins. If several have the same sum, the one closest to the root wins.
- If the tree has fewer than `count` levels, there is only one group: all levels of the tree. Then `first_level` is 0.
- The number of levels depends on the whole tree, not only on what is shown.

# Example

The tree from stage 1 with an alarm at node 4, and the points are alarm 10, sibling 3, ancestor 1:

```
level 0    node 0           1 point
level 1    node 1           1 point
level 2    nodes 3 and 4    13 points

best_levels(2, 1, points)  -> first_level 1, points 14
best_levels(2, 0, points)  -> first_level 0, points 2
best_levels(9, 0, points)  -> first_level 0, points 15
```

In the first call, node 1 is on level 1. Both the levels 0 and 1 and the levels 1 and 2 contain it, and the second group is better. In the second call, node 0 is on level 0, so only the levels 0 and 1 are possible.

# What I will ask

What would you store if this method was called much more often than `raise` and `clear`?
