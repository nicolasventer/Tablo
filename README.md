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
					 .with_data(rows)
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
std::cout << tablo::with_data(values).to_string();
std::cout << tablo::with_data(values).direction(tablo::EDirection::COLUMN).to_string();
```

## Installation

Copy [`include/tablo.hpp`](include/tablo.hpp) into your project and add its directory to the include path.

## Usage

```cpp
#include <tablo.hpp>

tablo::Settings settings;
settings.table_border(tablo::EBorderFlag::ALL);
settings.with_data(rows);
std::string table = settings.to_string();
```

`to_string_with_data(rows)` renders a `Vector2D` without storing it on the settings object.
1D data must go through `with_data`.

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

### Types

- `Vector1D`: `std::vector<std::optional<std::string>>`
- `Vector2D`: `std::vector<Vector1D>`
- `Error`: thrown for invalid span data; derives from `std::runtime_error`

### Flags

`EBorderFlag` values inherit from `uint32_t` and can be combined with `|`:

- `NONE`, `INSIDE_X`, `INSIDE_Y`, `OUTSIDE_X`, `OUTSIDE_Y`
- `X`, `Y`, `INSIDE`, `OUTSIDE`, `ALL`

`EDoubleBorderFlag` doubles only the inner edge of the selected row or column:

- `FIRST_ROW`: bottom of the first row
- `LAST_ROW`: top of the last row
- `FIRST_COL`: right of the first column
- `LAST_COL`: left of the last column
- `NONE`: no double rules

`EDirection` inherits from `uint8_t`:

- `ROW` (default), `COLUMN`

### Settings

Default construction uses `EBorderFlag::ALL`, `EDoubleBorderFlag::NONE`, `EDirection::ROW`, and empty data.

Setters return `Settings&` so they can be chained:

- `table_border(uint32_t)`: set which table rules are drawn
- `double_border(uint32_t)`: set which inner edges use double-line glyphs
- `direction(EDirection)`: set whether 1D data is laid out as a row or a column
- `with_data(Vector1D)`: store a copy of 1D table data
- `with_data(Vector2D)`: store a copy of 2D table data

Getters:

- `table_border()`: current border-rule flags
- `double_border()`: current double-border flags
- `direction()`: current 1D layout direction

Rendering:

- `to_string()`: render the stored data
- `to_string_with_data(Vector2D)`: render the given 2D data without replacing stored data

### Free functions

- `with_data(Vector1D)`: default settings that already hold the given 1D data
- `with_data(Vector2D)`: default settings that already hold the given 2D data
- `to_string_with_data(Vector2D)`: render 2D data with default settings
- `to_string_with_data(Vector2D, Settings)`: render 2D data with the given settings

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
