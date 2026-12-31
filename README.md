# Tablo

## Description

`Tablo` is a header-only C++20 library that renders typed tables for the terminal.
It is configurable, and it returns a `std::string` drawn with CP437 box-drawing characters.

## Features

- Header-only library
- Multiple cell types (`bool`, `int`, `double`, `std::string`, ...)
- Dynamic rows through `std::function`, evaluated on each render
- Colspan through `std::nullopt`
- Configurable borders through `EBorderFlag`
- First or last rows or columns highlighted through `ESpecialCellsFlag` and `ESpecialCellsHighlight` (double line, `BOLD`, or `UNDERLINE`)
- 1D data laid out as a row or a column through `EDirection`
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

	std::cout << settings.to_string() << '\n';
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

### API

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

	enum class ESpecialCellsHighlight : uint8_t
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
		// Defaults: EBorderFlag::ALL, ESpecialCellsFlag::NONE, ESpecialCellsHighlight::BOLD, EDirection::ROW, EAlign::LEFT,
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
		Settings& set_special_cells_highlight(ESpecialCellsHighlight value);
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
		[[nodiscard]] ESpecialCellsHighlight get_special_cells_highlight() const noexcept;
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

	namespace utils
	{
		// Join each element of `values` with `sep`. Default separator is ", ".
		template <typename Container>
		[[nodiscard]] std::string join(const Container& values, const char* sep = ", ");

		// Join each pair as `first`, `pair_sep`, `second`, then join those items with `sep`.
		// Defaults: pair_sep ": ", sep ", ".
		template <typename Container>
		[[nodiscard]] std::string join(const Container& values, const char* pair_sep = ": ", const char* sep = ", ");
	}

	// Pipe tag. `| render()` calls Settings::to_string().
	struct RenderTag
	{
	};
	RenderTag render();

	// Pipe tag. `| clone()` calls Settings::clone().
	struct CloneTag
	{
	};
	CloneTag clone();

	// Append one eager or lazy row through `|`.
	Settings& operator|(Settings& settings, const Vector1D& data);
	// Append every row of 2D table data through `|`.
	Settings& operator|(Settings& settings, const Vector2D& data);

	// Combine the given table rules with the current border-rule flags through `|`.
	Settings& operator|(Settings& settings, EBorderFlag value);
	// Combine the given flags with the current special-cell flags through `|`.
	Settings& operator|(Settings& settings, ESpecialCellsFlag value);

	// Set how special cells are highlighted through `|`.
	Settings& operator|(Settings& settings, ESpecialCellsHighlight value);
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
	Settings operator|(const Settings& settings, CloneTag);
	// Render the stored data to a table string through `| render()`.
	std::string operator|(const Settings& settings, RenderTag);
}
```

Setters return `Settings&` for chaining. Pipe `|` mutates a named `Settings` and returns `Settings&`, except `| clone()` which returns a new `Settings` and `| render()` which returns `std::string`.

Combine flag values with `|`. `add_*` ORs flags onto the current value; `set_*` replaces it. `|` with a flag calls the matching `add_*` method, so default borders stay `EBorderFlag::ALL` unless `set_table_border` replaces them.

Special cells keep a double-line inner edge and are highlighted with ANSI escapes from `get_special_cells_highlight` (default `BOLD`).

`tablo::utils::join` concatenates container elements into one string. The first overload joins values with `", "` by default. The pair overload joins each `first`/`second` with `": "`, then joins those items with `", "`. Callers use `tablo::utils::join`.

### Basic table (fluent)

```cpp
tablo::Vector2D rows = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
std::cout << tablo::Settings{}.add_data(rows).to_string();
```

```txt
┌────┬───┐
│ aa │ b │
├────┼───┤
│ c  │ d │
└────┴───┘
```

### Basic table (pipe)

```cpp
tablo::Settings settings;
std::cout << (settings
	| tablo::VectorData{"aa", "b"}
	| tablo::VectorData{"c", "d"}
	| tablo::render());
```

```txt
┌────┬───┐
│ aa │ b │
├────┼───┤
│ c  │ d │
└────┴───┘
```

### Borders

Default borders are `EBorderFlag::ALL`. `set_table_border` replaces the current rules.

```cpp
tablo::Vector2D rows = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
std::cout << tablo::Settings{}.set_table_border(tablo::EBorderFlag::NONE).add_data(rows).to_string();
std::cout << tablo::Settings{}.set_table_border(tablo::EBorderFlag::OUTSIDE).add_data(rows).to_string();
```

```txt
 aa  b 
 c   d 
```

```txt
┌───────┐
│ aa  b │
│ c   d │
└───────┘
```

### Special cells

`FIRST_ROW` draws a double-line inner edge and highlights the header with `BOLD` by default.

```cpp
tablo::Vector2D rows = {tablo::VectorData{"A", "B"}, tablo::VectorData{"1", "2"}};
std::cout << tablo::Settings{}
	.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
	.add_data(rows)
	.to_string();
```

```txt
┌───┬───┐
│ A │ B │
╞═══╪═══╡
│ 1 │ 2 │
└───┴───┘
```

```cpp
std::cout << tablo::Settings{}
	.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsFlag::FIRST_COL)
	.add_data(rows)
	.to_string();
```

```txt
┌───╥───┐
│ A ║ B │
╞═══╬═══╡
│ 1 ║ 2 │
└───╨───┘
```

### Direction

```cpp
tablo::VectorData values = {"1", "2", "3"};
std::cout << tablo::add_data(values).to_string();
std::cout << tablo::add_data(values).set_direction(tablo::EDirection::COLUMN).to_string();
```

```txt
┌───┬───┬───┐
│ 1 │ 2 │ 3 │
└───┴───┴───┘
```

```txt
┌───┐
│ 1 │
├───┤
│ 2 │
├───┤
│ 3 │
└───┘
```

### Colspan

`std::nullopt` continues the previous cell.

```cpp
tablo::Vector2D rows = {
	tablo::VectorData{"Name", "Value", std::nullopt},
	tablo::VectorData{"pi", "3.14", "approx"}
};
std::cout << tablo::Settings{}.add_data(rows).to_string();
```

```txt
┌──────┬───────────────┐
│ Name │ Value         │
├──────┼──────┬────────┤
│ pi   │ 3.14 │ approx │
└──────┴──────┴────────┘
```

### Alignment

```cpp
tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};
std::cout << tablo::Settings{}.set_align(tablo::EAlign::RIGHT).add_data(rows).to_string();
std::cout << tablo::Settings{}.set_align(tablo::EAlign::RIGHT, 1).add_data(rows).to_string();
```

```txt
┌──────┬─────┐
│ Item │ Qty │
├──────┼─────┤
│    A │   1 │
└──────┴─────┘
```

```txt
┌──────┬─────┐
│ Item │ Qty │
├──────┼─────┤
│ A    │   1 │
└──────┴─────┘
```

### Cell and table size in X

`Fixed(8)` draws an 8-column content field. `Flex` grows leftover terminal width and throws if the terminal size is unknown.

```cpp
std::cout << tablo::Settings{}.set_cell_size_x(8).add_data(tablo::VectorData{"hi"}).to_string();
```

```txt
┌──────────┐
│ hi       │
└──────────┘
```

If the table is wider than a known terminal, columns keep their minimum widths. Border lines are clipped and left empty, cell text ends with `...`, and the right border is omitted:

```txt
┌───────┬──────
│ alpha │ bravo...
└───────┴──────
```

### Text wrap or truncate

Text wider than the column uses the wrap mode. The default is `TRUNC_END`.

```cpp
tablo::VectorData text = {"hello world"};
std::cout << tablo::Settings{}.set_cell_size_x(8).add_data(text).to_string();
std::cout << tablo::Settings{}.set_cell_size_x(8).set_wrap(tablo::EWrap::TRUNC_START).add_data(text).to_string();
std::cout << tablo::Settings{}.set_cell_size_x(8).set_wrap(tablo::EWrap::TRUNC_MIDDLE).add_data(text).to_string();
```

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

```cpp
std::cout << tablo::Settings{}
	.set_cell_size_x(10)
	.set_wrap(tablo::EWrap::WORD)
	.add_data(tablo::VectorData{"the quick brown fox"})
	.to_string();
std::cout << tablo::Settings{}
	.set_cell_size_x(5)
	.set_wrap(tablo::EWrap::CHAR)
	.add_data(tablo::VectorData{"abcdefg"})
	.to_string();
```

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

## Build

Windows:

```bash
./init.bat
./build.bat
```

Linux:

```bash
./init.sh
./build.sh
```

Run the example:

```bash
./exec.bat
```

Run the doctest binary:

```bash
./build/tablo_tests.exe
```

On Linux the test binary is `./build/tablo_tests`.

## Planned features

See [`Planned_features.md`](Planned_features.md).

## License

This project is licensed under the MIT License.
See [`LICENSE`](LICENSE) for details.
