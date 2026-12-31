# Tablo

## Description

`Tablo` is a header-only C++20 library that renders typed tables for the terminal.
You fill `VectorData`, `Vector1D`, or `Vector2D`, configure a fluent `Settings` object, and get a
`std::string` drawn with CP437 box-drawing characters.

## Features

- Single header: `#include <tablo.hpp>`
- Cells as `CellData`: `bool`, `int`, `float`, `double`, `size_t`, `uint32_t`, `const char*`, `std::string`, or `std::string_view`
- `Vector1D` is one row: either a `VectorData` or a function that returns `VectorData`
- `std::nullopt` continues the previous cell as a colspan, or as a rowspan in 1D column mode
- Configurable border rules through `EBorderFlag`
- Special first or last rows or columns through `ESpecialCellsFlag`, with double-line inner edges and optional highlighting
- Special-cell highlighting through `ESpecialCellHighlight` (`NONE`, `BOLD`, or `UNDERLINE`; default `BOLD`)
- 1D layout as a row or a column through `EDirection`
- Column alignment through `EAlign` (`LEFT`, `CENTER`, or `RIGHT`; default `LEFT`)
- Column content width through `cell_size_x`: `Fixed` (implicit from `int`, default `0`) or `Flex`
- Column wrap through `EWrap` (`TRUNC_END`, `TRUNC_START`, `TRUNC_MIDDLE`, `WORD`, or `CHAR`; default `TRUNC_END`)
- Pipe syntax with `|` to append data, add flags, set exclusive options, clone, and render

## Examples

```cpp
#include <tablo.hpp>

#include <functional>
#include <iostream>
#include <string>

int main()
{
	const tablo::VectorData header = {"Item", "Qty", "Ready", "Note"};
	const tablo::VectorData washer = {"washer", 24, true, std::string("zinc")};

	int qty = 12;
	bool ready = false;
	std::string note = "bin 4";

	tablo::Settings settings;
	settings.set_table_border(tablo::EBorderFlag::ALL)
		.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
		.add_data(header)
		.add_data(washer)
		.add_data([&]() -> tablo::VectorData { return {"bolt", qty, ready, note}; });

	std::cout << settings.to_string() << '\n';

	qty = 24;
	ready = true;
	note = "restocked";

	std::cout << settings.to_string();
}
```

First render:

```txt
┌────────┬─────┬───────┬───────┐
│ Item   │ Qty │ Ready │ Note  │
╞════════╪═════╪═══════╪═══════╡
│ washer │ 24  │ true  │ zinc  │
├────────┼─────┼───────┼───────┤
│ bolt   │ 12  │ false │ bin 4 │
└────────┴─────┴───────┴───────┘
```

Second render, after the captured values change:

```txt
┌────────┬─────┬───────┬───────────┐
│ Item   │ Qty │ Ready │ Note      │
╞════════╪═════╪═══════╪═══════════╡
│ washer │ 24  │ true  │ zinc      │
├────────┼─────┼───────┼───────────┤
│ bolt   │ 24  │ true  │ restocked │
└────────┴─────┴───────┴───────────┘
```

1D data:

```cpp
const tablo::VectorData values = {1, 22, 333};
std::cout << tablo::add_data(values).to_string();
std::cout << tablo::add_data(values).set_direction(tablo::EDirection::COLUMN).to_string();
```

Pipe syntax:

```cpp
int status = 1;
tablo::Settings piped;
std::cout << (piped
	| tablo::VectorData{"status", "qty"}
	| [&]() -> tablo::VectorData { return {"ok", status}; }
	| tablo::VectorData{1, 5, 3}
	| tablo::ESpecialCellsFlag::FIRST_ROW
	| tablo::render());
```

## Installation

Copy [`include/tablo.hpp`](include/tablo.hpp) into your project and add its directory to the include path.

## Usage

```cpp
#include <tablo.hpp>

tablo::Settings settings;
settings.set_table_border(tablo::EBorderFlag::ALL);
settings.add_data(rows);
std::string table = settings.to_string();
```

`add_data` inserts rows onto the settings object. The default `index` of `-1` appends. Pass `0` to insert at the front, or any index up to the current row count to insert before that row. `VectorData` is stored as one eager row. `Vector1D` stores one eager or lazy row. `Vector2D` inserts every row of the block at that index. Functions run in `to_string()`, so a later call can show updated captured values. An index below `-1` or past the current row count throws `tablo::Error`.

`set_align` stores column alignment in a map. Index `-1` is the table default. A non-negative index overrides that column. `std::nullopt` removes a column override so the column falls back to the default. `std::nullopt` at `-1` resets the default to `LEFT`. The vector overload clears every column override, keeps the default, then applies each listed index. A colspan uses the origin column.

`set_cell_size_x` and `set_wrap` use the same index, `nullopt`, and vector rules. `Fixed(0)` keeps a content-sized column. `Fixed(N)` with `N > 0` is an exact content width; drawn column width is `N + 2` for the current padding. `Flex(w)` keeps at least the content width. If at least one column is `Flex`, the table grows to the terminal width. `Flex` throws `tablo::Error` when `get_terminal_size()` returns `0x0`. No column shrinks below its minimum content size. If a known terminal is narrower than the table, lines are clipped: border lines are left empty at the cut, cell text ends with `...`, and the right border is omitted.

`TRUNC_END`, `TRUNC_START`, and `TRUNC_MIDDLE` keep one line and insert `...`. `WORD` wraps on spaces. `CHAR` wraps by display width. A colspan uses the origin column wrap.

`|` is the pipe form of the same operations on a named `Settings` object. `|` with a row or `Vector2D` always appends. Indexed insert stays on `add_data(data, index)`. `|` with `EBorderFlag` or `ESpecialCellsFlag` calls the matching `add_*` method. `|` with `ESpecialCellHighlight`, `EDirection`, `EAlign`, `CellSizeX`, or `EWrap` calls the matching `set_*` method. `|` with `std::vector<std::optional<EAlign>>`, `std::vector<std::optional<CellSizeX>>`, or `std::vector<std::optional<EWrap>>` calls the matching vector setter. `| Flex(1)` and `| Fixed(8)` work because both convert to `CellSizeX`. There is no `| int` overload. `| clone()` returns a copy. `| render()` returns the same string as `to_string()`.

`const char*` and `std::string_view` cells are copied when the table is rendered. The pointed-to characters must stay valid until `to_string()`.

`get_terminal_size()` returns the visible stdout terminal size. `width` and `height` are `0` when stdout is not a terminal or the query fails.

On Windows, `to_string()` sets the console output code page to UTF-8 so the CP437 glyphs display correctly. Windows Terminal already uses UTF-8. In `cmd.exe` you can also run `chcp 65001`.

## API

Include the library with:

```cpp
#include <tablo.hpp>
```

```cpp
namespace tablo
{
	enum class EBorderFlag : uint8_t
	{
		NONE = 0,
		INSIDE_X = 1U << 0,
		INSIDE_Y = 1U << 1,
		LEFT_X = 1U << 2,
		RIGHT_X = 1U << 3,
		TOP_Y = 1U << 4,
		BOTTOM_Y = 1U << 5,
		OUTSIDE_X = LEFT_X | RIGHT_X,
		OUTSIDE_Y = TOP_Y | BOTTOM_Y,
		X = INSIDE_X | OUTSIDE_X,
		Y = INSIDE_Y | OUTSIDE_Y,
		INSIDE = INSIDE_X | INSIDE_Y,
		OUTSIDE = OUTSIDE_X | OUTSIDE_Y,
		ALL = INSIDE | OUTSIDE
	};

	enum class ESpecialCellsFlag : uint8_t
	{
		NONE = 0,
		FIRST_ROW = 1U << 0, // first row
		FIRST_COL = 1U << 1, // first column
		LAST_ROW = 1U << 2,  // last row
		LAST_COL = 1U << 3   // last column
	};

	enum class ESpecialCellHighlight : uint8_t
	{
		NONE,
		BOLD,
		UNDERLINE
	};

	constexpr EBorderFlag operator|(EBorderFlag lhs, EBorderFlag rhs) noexcept;
	constexpr ESpecialCellsFlag operator|(ESpecialCellsFlag lhs, ESpecialCellsFlag rhs) noexcept;

	enum class EDirection : uint8_t
	{
		ROW,
		COLUMN
	};

	enum class EAlign : uint8_t
	{
		LEFT,
		CENTER,
		RIGHT
	};

	struct Fixed
	{
		int value = 0;
		Fixed() = default;
		Fixed(int width);
	};

	struct Flex
	{
		double value = 1.0;
		Flex() = default;
		explicit Flex(double weight);
	};

	using CellSizeX = std::variant<Fixed, Flex>;

	enum class EWrap : uint8_t
	{
		TRUNC_END,
		TRUNC_START,
		TRUNC_MIDDLE,
		WORD,
		CHAR
	};

	using CellValue = std::variant<bool, int, float, double, size_t, uint32_t, const char*, std::string, std::string_view>;
	using CellData = std::optional<CellValue>;
	using VectorData = std::vector<CellData>;
	using Vector1D = std::variant<VectorData, std::function<VectorData()>>;
	using Vector2D = std::vector<Vector1D>;

	class Error : public std::runtime_error
	{
	public:
		// Construct a Tablo error with the given message.
		explicit Error(const std::string& message);
	};

	class Settings
	{
	public:
		// Create settings with default borders, direction, alignment, wrap, cell size, and empty data.
		// Defaults: EBorderFlag::ALL, ESpecialCellsFlag::NONE, ESpecialCellHighlight::BOLD, EDirection::ROW, EAlign::LEFT,
		// Fixed(0), EWrap::TRUNC_END.
		Settings();

		// Combine the given table rules with the current border-rule flags.
		Settings& add_table_border(EBorderFlag value);
		// Replace which table rules are drawn.
		Settings& set_table_border(EBorderFlag value);
		// Combine the given flags with the current special-cell flags.
		Settings& add_special_cells(ESpecialCellsFlag value);
		// Replace which first or last rows or columns are treated as special cells.
		Settings& set_special_cells(ESpecialCellsFlag value);
		// Set how special cells are highlighted. Default is BOLD.
		Settings& set_special_cell_highlight(ESpecialCellHighlight value);
		// Set whether 1D data is laid out as a row or a column.
		Settings& set_direction(EDirection value);
		// Set alignment for one column, or the table default when index is -1.
		// `nullopt` removes a column override. `nullopt` at -1 resets the default to LEFT.
		Settings& set_align(std::optional<EAlign> value, int index = -1);
		// Replace every column override. `nullopt` leaves that column on the table default.
		Settings& set_align(const std::vector<std::optional<EAlign>>& values);
		// Set content width for one column, or the table default when index is -1.
		// `nullopt` removes a column override. `nullopt` at -1 resets the default to Fixed(0).
		Settings& set_cell_size_x(std::optional<CellSizeX> value, int index = -1);
		// Set an exact content width from `int`, converted to `Fixed`.
		Settings& set_cell_size_x(int value, int index = -1);
		// Set an exact content width for one column, or the table default when index is -1.
		Settings& set_cell_size_x(Fixed value, int index = -1);
		// Set a Flex grow weight for one column, or the table default when index is -1.
		Settings& set_cell_size_x(Flex value, int index = -1);
		// Replace every column override. `nullopt` leaves that column on the table default.
		Settings& set_cell_size_x(const std::vector<std::optional<CellSizeX>>& values);
		// Set wrap for one column, or the table default when index is -1.
		// `nullopt` removes a column override. `nullopt` at -1 resets the default to TRUNC_END.
		Settings& set_wrap(std::optional<EWrap> value, int index = -1);
		// Replace every column override. `nullopt` leaves that column on the table default.
		Settings& set_wrap(const std::vector<std::optional<EWrap>>& values);
		// Insert one eager or lazy row. Default index -1 appends.
		Settings& add_data(const Vector1D& data, int index = -1);
		// Insert every row of 2D table data. Default index -1 appends.
		Settings& add_data(const Vector2D& data, int index = -1);

		// Return the current border-rule flags.
		[[nodiscard]] EBorderFlag get_table_border() const noexcept;
		// Return the current special-cell flags.
		[[nodiscard]] ESpecialCellsFlag get_special_cells() const noexcept;
		// Return the current special-cell highlight. Default is BOLD.
		[[nodiscard]] ESpecialCellHighlight get_special_cell_highlight() const noexcept;
		// Return the current 1D layout direction.
		[[nodiscard]] EDirection get_direction() const noexcept;
		// Return the alignment for a column, or the table default when index is -1.
		[[nodiscard]] EAlign get_align(int index = -1) const;
		// Return the content width for a column, or the table default when index is -1.
		[[nodiscard]] CellSizeX get_cell_size_x(int index = -1) const;
		// Return the wrap mode for a column, or the table default when index is -1.
		[[nodiscard]] EWrap get_wrap(int index = -1) const;

		// Return a copy of the current settings.
		[[nodiscard]] Settings clone() const;

		// Render the stored data to a table string.
		[[nodiscard]] std::string to_string() const;
	};

	// Return default settings that already hold the given 1D data.
	Settings add_data(const Vector1D& data);
	// Return default settings that already hold the given 2D data.
	Settings add_data(const Vector2D& data);

	struct TerminalSize
	{
		size_t width = 0;
		size_t height = 0;
	};

	// Return the visible stdout terminal size. Width and height are 0 when stdout is not a terminal or the query fails.
	[[nodiscard]] TerminalSize get_terminal_size();

	// Pipe tag. `| render()` calls Settings::to_string().
	struct render_tag {};
	render_tag render();

	// Pipe tag. `| clone()` calls Settings::clone().
	struct clone_tag {};
	clone_tag clone();

	// Append one eager or lazy row through `|`.
	Settings& operator|(Settings& settings, const Vector1D& data);
	// Append every row of 2D table data through `|`.
	Settings& operator|(Settings& settings, const Vector2D& data);

	// Combine the given table rules with the current border-rule flags through `|`.
	Settings& operator|(Settings& settings, EBorderFlag value);
	// Combine the given flags with the current special-cell flags through `|`.
	Settings& operator|(Settings& settings, ESpecialCellsFlag value);

	// Set how special cells are highlighted through `|`.
	Settings& operator|(Settings& settings, ESpecialCellHighlight value);
	// Set whether 1D data is laid out as a row or a column through `|`.
	Settings& operator|(Settings& settings, EDirection value);
	// Set the default table alignment through `|`.
	Settings& operator|(Settings& settings, EAlign value);
	// Replace every column alignment override through `|`.
	Settings& operator|(Settings& settings, const std::vector<std::optional<EAlign>>& values);
	// Set the default table content width through `|`.
	Settings& operator|(Settings& settings, CellSizeX value);
	// Replace every column content-width override through `|`.
	Settings& operator|(Settings& settings, const std::vector<std::optional<CellSizeX>>& values);
	// Set the default table wrap through `|`.
	Settings& operator|(Settings& settings, EWrap value);
	// Replace every column wrap override through `|`.
	Settings& operator|(Settings& settings, const std::vector<std::optional<EWrap>>& values);

	// Return a copy of the settings through `| clone()`.
	Settings operator|(const Settings& settings, clone_tag);
	// Render the stored data to a table string through `| render()`.
	std::string operator|(const Settings& settings, render_tag);
}
```

Setters return `Settings&` for chaining. Pipe `|` mutates a named `Settings` and returns `Settings&`, except `| clone()` which returns a new `Settings` and `| render()` which returns `std::string`.

Combine flag values with `|`. `add_*` ORs flags onto the current value; `set_*` replaces it. `|` with a flag calls the matching `add_*` method, so default borders stay `EBorderFlag::ALL` unless `set_table_border` replaces them.

Special cells keep a double-line inner edge and are highlighted with ANSI escapes from `get_special_cell_highlight` (default `BOLD`).

### Cell size and wrap

`Fixed(8)` draws an 8-column content field. Text wider than that field uses the column wrap mode:

```txt
┌──────────┐
│ hello... │
└──────────┘
```

```txt
┌──────────┐
│ ...world │
└──────────┘
```

```txt
┌──────────┐
│ he...rld │
└──────────┘
```

`WORD` and `CHAR` can increase row height:

```txt
┌────────────┐
│ the quick  │
│ brown fox  │
└────────────┘
```

```txt
┌───────┐
│ abcde │
│ fg    │
└───────┘
```

If the table is wider than a known terminal, columns keep their minimum widths. Border lines are clipped and left empty, cell text ends with `...`, and the right border is omitted:

```txt
┌───────┬──────
│ alpha │ bravo...
└───────┴──────
```

### Spans

`std::nullopt` continues the previous cell:

- colspan in 2D data and in 1D row mode
- rowspan in 1D column mode

A leading `std::nullopt` with no previous cell throws `tablo::Error`.

## Build

_Change `.bat` to `.sh` for Linux._

```bash
./init.bat
./build.bat
```

Run the example:

```bash
./exec.bat
```

Run the doctest binary:

```bash
./build/tablo_tests.exe
```

## Planned features

See [`Planned_features.md`](Planned_features.md).

## License

This project is licensed under the MIT License.
See [`LICENSE`](LICENSE) for details.
