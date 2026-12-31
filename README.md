# Tablo

## Description

`Tablo` is a header-only C++20 library that renders string tables for the terminal.
You fill a `Vector1D` or `Vector2D`, configure a fluent `Settings` object, and get a
`std::string` drawn with CP437 box-drawing characters.

## Features

- Single header: `#include <tablo.hpp>`
- `Vector1D` and `Vector2D` cells as `std::optional<std::string>`
- `std::nullopt` continues the previous cell as a colspan, or as a rowspan in 1D column mode
- Configurable border rules through `EBorderFlag`
- Double-line inner edges on the first or last row or column through `EDoubleBorderFlag`
- 1D layout as a row or a column through `EDirection`

## Examples

```cpp
#include <tablo.hpp>
#include <iostream>
#include <optional>

int main()
{
	tablo::Vector2D rows = {
		{ "Part", "Qty", "Note" },
		{ "bolt", "12", "M6" },
		{ "washer", "24", "fits M6\nspare in bin 4" },
		{ "hex nut", "12", "zinc" },
		{ "steel bracket", "4", "wall mount" },
		{ "cable tie", "50", "black" },
		{ "dowel pin", "8", "6 mm" }
	};

	std::cout << tablo::Settings{}
					 .table_border(tablo::EBorderFlag::ALL)
					 .double_border(tablo::EDoubleBorderFlag::FIRST_ROW)
					 .add_data(rows)
					 .to_string();
}
```

Expected output:

```txt
┌───────────────┬─────┬────────────────┐
│ Part          │ Qty │ Note           │
╞═══════════════╪═════╪════════════════╡
│ bolt          │ 12  │ M6             │
├───────────────┼─────┼────────────────┤
│ washer        │ 24  │ fits M6        │
│               │     │ spare in bin 4 │
├───────────────┼─────┼────────────────┤
│ hex nut       │ 12  │ zinc           │
├───────────────┼─────┼────────────────┤
│ steel bracket │ 4   │ wall mount     │
├───────────────┼─────┼────────────────┤
│ cable tie     │ 50  │ black          │
├───────────────┼─────┼────────────────┤
│ dowel pin     │ 8   │ 6 mm           │
└───────────────┴─────┴────────────────┘
```

1D data:

```cpp
tablo::Vector1D values = { "1", "22", "333" };
std::cout << tablo::add_data(values).to_string();
std::cout << tablo::add_data(values).direction(tablo::EDirection::COLUMN).to_string();
```

## Installation

Copy [`include/tablo.hpp`](include/tablo.hpp) into your project and add its directory to the include path.

## Usage

```cpp
#include <tablo.hpp>

tablo::Settings settings;
settings.table_border(tablo::EBorderFlag::ALL);
settings.add_data(rows);
std::string table = settings.to_string();
```

`add_data` appends rows onto the settings object. `Vector1D` is stored as one row.

On Windows, use a UTF-8 console so the CP437 glyphs display correctly:

```cpp
SetConsoleOutputCP(CP_UTF8);
```

Windows Terminal already uses UTF-8. In `cmd.exe` you can also run `chcp 65001`.

## API

Include the library with:

```cpp
#include <tablo.hpp>
```

```cpp
namespace tablo
{
	namespace EBorderFlag
	{
		enum Type : uint8_t
		{
			NONE = 0,
			INSIDE_X = 1U << 0,
			INSIDE_Y = 1U << 1,
			OUTSIDE_X = 1U << 2,
			OUTSIDE_Y = 1U << 3,
			X = INSIDE_X | OUTSIDE_X,
			Y = INSIDE_Y | OUTSIDE_Y,
			INSIDE = INSIDE_X | INSIDE_Y,
			OUTSIDE = OUTSIDE_X | OUTSIDE_Y,
			ALL = INSIDE | OUTSIDE
		};
	} // namespace EBorderFlag

	namespace EDoubleBorderFlag
	{
		enum Type : uint8_t
		{
			NONE = 0,
			FIRST_ROW = 1U << 0, // bottom of the first row
			FIRST_COL = 1U << 1, // right of the first column
			LAST_ROW = 1U << 2,  // top of the last row
			LAST_COL = 1U << 3   // left of the last column
		};
	} // namespace EDoubleBorderFlag

	enum class EDirection : uint8_t
	{
		ROW,
		COLUMN
	};

	using Vector1D = std::vector<std::optional<std::string>>;
	using Vector2D = std::vector<Vector1D>;

	class Error : public std::runtime_error
	{
	public:
		// Construct a Tablo error with the given message.
		explicit Error(std::string const& message);
	};

	class Settings
	{
	public:
		// Create settings with default borders, direction, and empty data.
		// Defaults: EBorderFlag::ALL, EDoubleBorderFlag::NONE, EDirection::ROW.
		Settings() noexcept;

		// Set which table rules are drawn.
		Settings& table_border(uint8_t value);
		// Set which inner edges use double-line glyphs.
		Settings& double_border(uint8_t value);
		// Set whether 1D data is laid out as a row or a column.
		Settings& direction(EDirection value);
		// Append 1D table data as one row.
		Settings& add_data(Vector1D const& data);
		// Append every row of 2D table data.
		Settings& add_data(Vector2D const& data);

		// Return the current border-rule flags.
		[[nodiscard]] uint8_t table_border() const noexcept;
		// Return the current double-border flags.
		[[nodiscard]] uint8_t double_border() const noexcept;
		// Return the current 1D layout direction.
		[[nodiscard]] EDirection direction() const noexcept;

		// Return a copy of the current settings.
		[[nodiscard]] Settings clone() const;

		// Render the stored data to a table string.
		[[nodiscard]] std::string to_string() const;
	};

	// Return default settings that already hold the given 1D data.
	Settings add_data(Vector1D const& data);
	// Return default settings that already hold the given 2D data.
	Settings add_data(Vector2D const& data);
}
```

Setters return `Settings&` so they can be chained. `EBorderFlag` and `EDoubleBorderFlag` values can be combined with `|`.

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
