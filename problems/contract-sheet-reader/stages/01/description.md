# The story

This is what the page of the trading desk looks like:

```
Contracts, please keep this up to date!
%
| Contract
| Hours
| Expiry
%
| Crude Oil
| 09:00 to 14:30,
  closed on holidays
| third Friday
% new since May
| Gold
| 08:20 to 13:30
```

The first row of the table contains the titles of the columns. Every other row is one contract. Nobody will move this to a real database this year, so you have to read the page as it is.

# How the page is written

- A line that starts with `%` begins a new row. The rest of this line is a comment and is ignored.
- A line that starts with `|` begins a new cell in the current row. The text of the cell starts after the `|`. It goes on over the next lines until the next cell, the next row or the end of the page.
- Only the first character of a line counts. A `%` or `|` in any other place is ordinary text, also if there are only spaces before it.
- Text before the first row is ignored, also if it has lines with `|`. Text in a row before its first cell is ignored too.
- A row without any cell does not exist. It is not counted.
- The first row that has cells is the title row.

# What to build

- `Sheet(text)` reads the page. `text` is the whole page.
- `row_count()` returns the number of rows, without the title row. It is 0 if there is no table.
- `column(title)` returns the index of the column with this title. The first column has the index 0. If two columns have the same title, it is the first one. If no column has it, the result is `nullopt`.
- `cell(row, column)` returns the text of one cell. `row` 0 is the first row after the title row, and `column` 0 is the first cell of a row. It throws `std::out_of_range` if this row does not exist. If the row has fewer cells, the result is an empty text, for any column number.

# The rules

- For cells and titles, spaces, tabs and line breaks (`\n` and `\r`) at the beginning and at the end are removed. Everything inside stays exactly as it is.
- A cell can be empty. It still counts as a cell, so the cells after it keep their column.
- `cell` returns a `std::string_view` that points into the text inside the sheet. Reading a cell copies nothing. The view is valid as long as this sheet exists and is not changed.
- A `Sheet` can be copied and moved. The new sheet works on its own, also when the old one is already destroyed. This has to work for very short pages too.

# Example

For the page above:

```
row_count()       -> 2
column("Expiry")  -> 2
column("Price")   -> nullopt
cell(0, 0)        -> "Crude Oil"
cell(0, 1)        -> "09:00 to 14:30,\n  closed on holidays"
cell(1, 0)        -> "Gold"
cell(1, 2)        -> ""         // this cell is missing
cell(2, 0)        -> std::out_of_range
```

# What I will ask

- What do you store for each cell, and what happens to it when somebody copies the sheet?
