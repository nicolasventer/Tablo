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

`|` is the pipe form of the same operations on a named `Settings` object. `|` with a row or `Vector2D` always appends. Indexed insert stays on `add_data(data, index)`. `|` with `EBorderFlag` or `ESpecialCellsFlag` calls the matching `add_*` method. `|` with `ESpecialCellHighlight`, `EDirection`, or `EAlign` calls the matching `set_*` method. `|` with `std::vector<std::optional<EAlign>>` calls the vector `set_align` overload. `| clone()` returns a copy. `| render()` returns the same string as `to_string()`.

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
		// Create settings with default borders, direction, alignment, and empty data.
		// Defaults: EBorderFlag::ALL, ESpecialCellsFlag::NONE, ESpecialCellHighlight::BOLD, EDirection::ROW, EAlign::LEFT.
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

	// Return a copy of the settings through `| clone()`.
	Settings operator|(const Settings& settings, clone_tag);
	// Render the stored data to a table string through `| render()`.
	std::string operator|(const Settings& settings, render_tag);
}
```

Setters return `Settings&` for chaining. Pipe `|` mutates a named `Settings` and returns `Settings&`, except `| clone()` which returns a new `Settings` and `| render()` which returns `std::string`.

Combine flag values with `|`. `add_*` ORs flags onto the current value; `set_*` replaces it. `|` with a flag calls the matching `add_*` method, so default borders stay `EBorderFlag::ALL` unless `set_table_border` replaces them.

Special cells keep a double-line inner edge and are highlighted with ANSI escapes from `get_special_cell_highlight` (default `BOLD`).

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
