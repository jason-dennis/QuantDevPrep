# The story

An archive has hundreds of thousands of photos. People search in it with conditions: the size, the year, or a tag such as "beach". More conditions will come, and the search itself should not have to change for that.

# What is already there

The struct `Photo` has the name of the photo, its size in bytes, the year, and its tags. The class `Filter` is an interface with one method: `matches(photo)` returns whether the photo fulfills the condition. `FilterPtr` is a `std::unique_ptr<Filter>`.

# What to build

Write three functions that create filters. The classes behind them are your choice.

- `larger_than(bytes)` matches photos that have more than `bytes` bytes.
- `taken_between(first_year, last_year)` matches photos from these years. Both years are included. If `first_year` is larger than `last_year`, nothing matches.
- `has_tag(tag)` matches photos that have exactly this tag. Upper and lower case are different.

Then write the search:

- `find_photos(photos, filter)` returns the names of all matching photos, in the same order as in `photos`. It asks the filter exactly once for every photo.

# The rules

- The filter that `has_tag` returns owns its text. It must still work when the original text does not exist any more.
- `find_photos` must work with every class that implements `Filter`, also with ones that you do not know.

# Example

```
photos = { {"sea.jpg",  2000000, 2021, {"beach", "sun"}},
           {"cat.jpg",   300000, 2021, {"cat"}},
           {"town.jpg", 1000000, 2019, {}} }

find_photos(photos, *larger_than(1000000))
    -> {"sea.jpg"}
find_photos(photos, *taken_between(2020, 2021))
    -> {"sea.jpg", "cat.jpg"}
find_photos(photos, *has_tag("cat"))
    -> {"cat.jpg"}
```

# What I will ask

- Why does `Filter` have a virtual destructor?
- What are the advantages and disadvantages of a `std::function<bool(const Photo&)>` instead of this interface?
