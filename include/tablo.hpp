#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <unistd.h>

#include <sys/ioctl.h>
#endif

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
		FIRST_ROW = 1U << 0,
		FIRST_COL = 1U << 1,
		LAST_ROW = 1U << 2,
		LAST_COL = 1U << 3
	};

	enum class ESpecialCellHighlight : uint8_t
	{
		NONE,
		BOLD,
		UNDERLINE
	};

	// Combine two border-rule flags.
	constexpr EBorderFlag operator|(EBorderFlag lhs, EBorderFlag rhs) noexcept;
	// Combine two special-cell flags.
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

	private:
		// Convert an add_data index into a row position. -1 appends.
		[[nodiscard]] size_t resolve_data_index(int index) const;

		EBorderFlag table_border_ = EBorderFlag::ALL;
		ESpecialCellsFlag special_cells_ = ESpecialCellsFlag::NONE;
		ESpecialCellHighlight special_cell_highlight_ = ESpecialCellHighlight::BOLD;
		EDirection direction_ = EDirection::ROW;
		std::map<int, EAlign> align_{{-1, EAlign::LEFT}};
		Vector2D data_2d_;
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
	struct render_tag
	{
	};
	// Return the pipe tag that renders a table string.
	render_tag render();

	// Pipe tag. `| clone()` calls Settings::clone().
	struct clone_tag
	{
	};
	// Return the pipe tag that copies settings.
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

	namespace detail
	{

		inline constexpr size_t PADDING_X = 1;

		struct Cell
		{
			std::string text;
			size_t row = 0;
			size_t col = 0;
			size_t row_span = 1;
			size_t col_span = 1;
		};

		struct Grid
		{
			size_t row_count = 0;
			size_t col_count = 0;
			std::vector<Cell> cells;
			std::vector<std::vector<size_t>> origin;
		};

		struct Layout
		{
			std::vector<size_t> col_width;
			std::vector<size_t> row_height;
			std::vector<std::vector<std::string>> cell_lines;
		};

		// Set the Windows console output code page to UTF-8 and enable ANSI escape sequences.
		void enable_utf8();
		// Return true when `flags` contains `bit`.
		template <typename T> bool has_flag(T flags, T bit) noexcept;
		// Decode one UTF-8 code point starting at `index`. Writes the code point and returns the number of bytes consumed.
		// Invalid or truncated sequences consume one byte and return that lead byte.
		size_t decode_utf8(std::string_view text, size_t index, char32_t& codepoint);
		// Return the terminal display width of a Unicode code point: 0 for combining or control characters, 2 for East-Asian wide
		// or fullwidth characters, otherwise 1.
		int codepoint_width(char32_t codepoint) noexcept;
		// Return the terminal display width of a UTF-8 string.
		size_t display_width(std::string_view text);
		// Split cell text on `\n` and drop `\r`.
		std::vector<std::string> split_lines(const std::string& text);
		// Align `text` in a field of `width` columns, with one space of horizontal padding.
		// Apply `highlight` to non-empty text after measuring its unstyled display width.
		std::string pad_line(std::string_view text, size_t width, ESpecialCellHighlight highlight, EAlign align);
		// Convert one cell value to display text.
		std::string cell_text(const CellData& cell);
		// Evaluate a lazy row, or return the stored eager row.
		VectorData materialize_row(const Vector1D& row);
		// Evaluate every stored row.
		std::vector<VectorData> materialize(const Vector2D& data);

		// Turn one data row into origin cells, treating `nullopt` as a colspan continuation.
		void expand_row(const VectorData& row, size_t row_index, Grid& grid);
		// Turn 1D column data into origin cells, treating `nullopt` as a rowspan continuation.
		void expand_column(const VectorData& data, Grid& grid);
		// Add empty cells so every row has the same column count.
		void pad_jagged_rows(Grid& grid);
		// Fill the occupancy grid so each slot points at its origin cell.
		void index_origins(Grid& grid);
		// Build a grid from 2D data.
		Grid make_grid(const std::vector<VectorData>& data);
		// Build a grid from 1D data using the selected direction.
		Grid make_grid(const VectorData& data, EDirection direction);

		// Return true when the cell occupies the given row and column.
		bool cell_covers(const Cell& cell, size_t row, size_t col) noexcept;
		// Return true when the origin cell covers a flagged special row or column.
		bool cell_is_special(const Grid& grid, const Settings& settings, const Cell& cell) noexcept;
		// Return the origin cell that owns the given grid slot.
		const Cell& origin_cell(const Grid& grid, size_t row, size_t col);
		// Return true when the cell at this slot continues into the next row.
		bool vertical_span_crosses(const Grid& grid, size_t row, size_t col) noexcept;
		// Return true when the cell at this slot continues into the next column.
		bool horizontal_span_crosses(const Grid& grid, size_t row, size_t col) noexcept;
		// Return true when a horizontal separator under `row` should be emitted.
		bool separator_drawn(const Grid& grid, const Settings& settings, size_t row);

		// Return true when a horizontal rule exists at this border row and column.
		bool horizontal_rule_present(const Grid& grid, const Settings& settings, size_t border_row, size_t col);
		// Return true when a vertical rule exists at this border column and row.
		bool vertical_rule_present(const Grid& grid, const Settings& settings, size_t border_col, size_t row);
		// Return true when the border settings reserve a vertical slot at this column edge.
		bool vertical_slot_present(const Grid& grid, const Settings& settings, size_t border_col);
		// Return 0, 1, or 2 for a missing, single, or double horizontal rule.
		int horizontal_rule_weight(const Grid& grid, const Settings& settings, size_t border_row, size_t col);
		// Return 0, 1, or 2 for a missing, single, or double vertical rule.
		int vertical_rule_weight(const Grid& grid, const Settings& settings, size_t border_col, size_t row);
		// Score how well a candidate box glyph matches the requested arm weights.
		int glyph_score(int want_left,
			int want_right,
			int want_up,
			int want_down,
			int got_left,
			int got_right,
			int got_up,
			int got_down) noexcept;
		// Pick the CP437 junction glyph for the four arm weights.
		const char* box_glyph(int left, int right, int up, int down) noexcept;

		// Return the widest display line of a cell, excluding padding.
		size_t cell_content_width(const Cell& cell);
		// Return the drawn width of a cell, including spanned columns and skipped inner rules.
		size_t spanned_width(const Layout& layout, const Settings& settings, const Cell& cell);
		// Compute column widths from cell content and colspan.
		void compute_col_widths(const Grid& grid, const Settings& settings, Layout& layout);
		// Return the visual line index of a cell slice inside a possibly rowspaned cell.
		size_t visual_offset(
			const Grid& grid, const Layout& layout, const Settings& settings, const Cell& cell, size_t row, size_t line);
		// Split cell text and compute each row height, expanding rowspan cells when needed.
		void compute_row_heights(const Grid& grid, const Settings& settings, Layout& layout);

		// Append the junction glyph for one border intersection.
		void append_junction(std::string& out, const Grid& grid, const Settings& settings, size_t border_row, size_t border_col);
		// Append the horizontal rule glyphs for one column.
		void append_horizontal_rule(
			std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t border_row, size_t col);
		// Append one visual line of a cell.
		void append_cell_slice(std::string& out,
			const Grid& grid,
			const Settings& settings,
			const Layout& layout,
			size_t row,
			size_t col,
			size_t line);
		// Draw a top or bottom outer border line.
		void draw_horizontal_border(
			std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t border_row);
		// Draw every visual line of one table row.
		void draw_row_lines(std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t row);
		// Draw the separator under a row, or the continuation of a rowspan cell.
		void draw_separator(std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t row);

		// Lay out the grid and return the finished table string.
		std::string render(const Grid& grid, const Settings& settings);

	} // namespace detail

	// -------------------------------------------------------------------------
	// Public implementations
	// -------------------------------------------------------------------------

	// Construct a Tablo error with the given message.
	inline Error::Error(const std::string& message) : std::runtime_error(message) {}

	// Combine two border-rule flags.
	constexpr EBorderFlag operator|(EBorderFlag lhs, EBorderFlag rhs) noexcept
	{
		// Combined flag values are valid even when they are not named enumerators.
		return static_cast<EBorderFlag>( // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
			static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs));
	}

	// Combine two special-cell flags.
	constexpr ESpecialCellsFlag operator|(ESpecialCellsFlag lhs, ESpecialCellsFlag rhs) noexcept
	{
		// Combined flag values are valid even when they are not named enumerators.
		return static_cast<ESpecialCellsFlag>( // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
			static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs));
	}

	// Create settings with default borders, direction, alignment, and empty data.
	inline Settings::Settings() = default;

	// Combine the given table rules with the current border-rule flags.
	inline Settings& Settings::add_table_border(EBorderFlag value)
	{
		table_border_ = table_border_ | value;
		return *this;
	}

	// Replace which table rules are drawn.
	inline Settings& Settings::set_table_border(EBorderFlag value)
	{
		table_border_ = value;
		return *this;
	}

	// Combine the given flags with the current special-cell flags.
	inline Settings& Settings::add_special_cells(ESpecialCellsFlag value)
	{
		special_cells_ = special_cells_ | value;
		return *this;
	}

	// Replace which first or last rows or columns are treated as special cells.
	inline Settings& Settings::set_special_cells(ESpecialCellsFlag value)
	{
		special_cells_ = value;
		return *this;
	}

	// Set how special cells are highlighted. Default is BOLD.
	inline Settings& Settings::set_special_cell_highlight(ESpecialCellHighlight value)
	{
		special_cell_highlight_ = value;
		return *this;
	}

	// Set whether 1D data is laid out as a row or a column.
	inline Settings& Settings::set_direction(EDirection value)
	{
		direction_ = value;
		return *this;
	}

	// Set alignment for one column, or the table default when index is -1.
	// `nullopt` removes a column override. `nullopt` at -1 resets the default to LEFT.
	inline Settings& Settings::set_align(std::optional<EAlign> value, int index)
	{
		if (index < -1) throw Error("tablo: set_align index out of range");
		if (value.has_value()) align_[index] = *value;
		else if (index == -1) align_[-1] = EAlign::LEFT;
		else align_.erase(index);
		return *this;
	}

	// Replace every column override. `nullopt` leaves that column on the table default.
	inline Settings& Settings::set_align(const std::vector<std::optional<EAlign>>& values)
	{
		for (auto it = align_.begin(); it != align_.end();)
		{
			if (it->first >= 0) it = align_.erase(it);
			else ++it;
		}
		int index = 0;
		for (const std::optional<EAlign>& value : values)
		{
			if (value.has_value()) align_[index] = *value;
			++index;
		}
		return *this;
	}

	// Convert an add_data index into a row position. -1 appends.
	inline size_t Settings::resolve_data_index(int index) const
	{
		if (index == -1) return data_2d_.size();
		if (index < -1 || static_cast<size_t>(index) > data_2d_.size()) throw Error("tablo: add_data index out of range");
		return static_cast<size_t>(index);
	}

	// Insert one eager or lazy row. Default index -1 appends.
	inline Settings& Settings::add_data(const Vector1D& data, int index)
	{
		const auto pos = static_cast<Vector2D::difference_type>(resolve_data_index(index));
		data_2d_.insert(data_2d_.begin() + pos, data);
		return *this;
	}

	// Insert every row of 2D table data. Default index -1 appends.
	inline Settings& Settings::add_data(const Vector2D& data, int index)
	{
		const auto pos = static_cast<Vector2D::difference_type>(resolve_data_index(index));
		data_2d_.insert(data_2d_.begin() + pos, data.begin(), data.end());
		return *this;
	}

	// Return the current border-rule flags.
	inline EBorderFlag Settings::get_table_border() const noexcept { return table_border_; }

	// Return the current special-cell flags.
	inline ESpecialCellsFlag Settings::get_special_cells() const noexcept { return special_cells_; }

	// Return the current special-cell highlight. Default is BOLD.
	inline ESpecialCellHighlight Settings::get_special_cell_highlight() const noexcept { return special_cell_highlight_; }

	// Return the current 1D layout direction.
	inline EDirection Settings::get_direction() const noexcept { return direction_; }

	// Return the alignment for a column, or the table default when index is -1.
	inline EAlign Settings::get_align(int index) const
	{
		if (index < -1) throw Error("tablo: get_align index out of range");
		if (index >= 0)
		{
			const auto found = align_.find(index);
			if (found != align_.end()) return found->second;
		}
		const auto fallback = align_.find(-1);
		if (fallback != align_.end()) return fallback->second;
		return EAlign::LEFT;
	}

	// Return a copy of the current settings.
	inline Settings Settings::clone() const { return *this; }

	// Render the stored data to a table string.
	inline std::string Settings::to_string() const
	{
		detail::enable_utf8();
		if (data_2d_.empty()) return {};
		const std::vector<VectorData> rows = detail::materialize(data_2d_);
		if (direction_ == EDirection::COLUMN && rows.size() == 1)
			return detail::render(detail::make_grid(rows.front(), EDirection::COLUMN), *this);
		return detail::render(detail::make_grid(rows), *this);
	}

	// Return default settings that already hold the given 1D data.
	inline Settings add_data(const Vector1D& data)
	{
		Settings settings;
		settings.add_data(data);
		return settings;
	}

	// Return default settings that already hold the given 2D data.
	inline Settings add_data(const Vector2D& data)
	{
		Settings settings;
		settings.add_data(data);
		return settings;
	}

	// Return the visible stdout terminal size. Width and height are 0 when stdout is not a terminal or the query fails.
	inline TerminalSize get_terminal_size()
	{
		TerminalSize size;

#ifdef _WIN32
		HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
		if (output == INVALID_HANDLE_VALUE || output == nullptr) return size;

		CONSOLE_SCREEN_BUFFER_INFO info{};
		if (GetConsoleScreenBufferInfo(output, &info) == 0) return size;

		const int width = static_cast<int>(info.srWindow.Right) - static_cast<int>(info.srWindow.Left) + 1;
		const int height = static_cast<int>(info.srWindow.Bottom) - static_cast<int>(info.srWindow.Top) + 1;
		if (width <= 0 || height <= 0) return size;

		size.width = static_cast<size_t>(width);
		size.height = static_cast<size_t>(height);
#elif defined(__unix__) || defined(__APPLE__)
		winsize window{};
		if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) != 0) return size;
		if (window.ws_col == 0 || window.ws_row == 0) return size;

		size.width = window.ws_col;
		size.height = window.ws_row;
#endif

		return size;
	}

	// Return the pipe tag that renders a table string.
	inline render_tag render() { return {}; }

	// Return the pipe tag that copies settings.
	inline clone_tag clone() { return {}; }

	// Append one eager or lazy row through `|`.
	inline Settings& operator|(Settings& settings, const Vector1D& data) { return settings.add_data(data); }

	// Append every row of 2D table data through `|`.
	inline Settings& operator|(Settings& settings, const Vector2D& data) { return settings.add_data(data); }

	// Combine the given table rules with the current border-rule flags through `|`.
	inline Settings& operator|(Settings& settings, EBorderFlag value) { return settings.add_table_border(value); }

	// Combine the given flags with the current special-cell flags through `|`.
	inline Settings& operator|(Settings& settings, ESpecialCellsFlag value) { return settings.add_special_cells(value); }

	// Set how special cells are highlighted through `|`.
	inline Settings& operator|(Settings& settings, ESpecialCellHighlight value)
	{
		return settings.set_special_cell_highlight(value);
	}

	// Set whether 1D data is laid out as a row or a column through `|`.
	inline Settings& operator|(Settings& settings, EDirection value) { return settings.set_direction(value); }

	// Set the default table alignment through `|`.
	inline Settings& operator|(Settings& settings, EAlign value) { return settings.set_align(value); }

	// Replace every column alignment override through `|`.
	inline Settings& operator|(Settings& settings, const std::vector<std::optional<EAlign>>& values)
	{
		return settings.set_align(values);
	}

	// Return a copy of the settings through `| clone()`.
	inline Settings operator|(const Settings& settings, clone_tag) { return settings.clone(); }

	// Render the stored data to a table string through `| render()`.
	inline std::string operator|(const Settings& settings, render_tag) { return settings.to_string(); }

	// -------------------------------------------------------------------------
	// Private implementations
	// -------------------------------------------------------------------------

	namespace detail
	{

		// Set the Windows console output code page to UTF-8 and enable ANSI escape sequences.
		inline void enable_utf8()
		{
#ifdef _WIN32
			SetConsoleOutputCP(CP_UTF8);
			HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
			if (output == INVALID_HANDLE_VALUE || output == nullptr) return;

			DWORD mode = 0;
			if (GetConsoleMode(output, &mode) == 0) return;
			SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
		}

		// Return true when `flags` contains `bit`.
		template <typename T> inline bool has_flag(T flags, T bit) noexcept
		{
			return (static_cast<std::underlying_type_t<T>>(flags) & static_cast<std::underlying_type_t<T>>(bit)) != 0;
		}

		// Decode one UTF-8 code point starting at `index`. Writes the code point and returns the number of bytes consumed.
		// Invalid or truncated sequences consume one byte and return that lead byte.
		inline size_t decode_utf8(std::string_view text, size_t index, char32_t& codepoint)
		{
			const auto lead = static_cast<unsigned char>(text[index]);
			if (lead < 0x80)
			{
				codepoint = lead;
				return 1;
			}

			size_t length = 0;
			char32_t value = 0;
			if ((lead & 0xE0) == 0xC0)
			{
				length = 2;
				value = lead & 0x1F;
			}
			else if ((lead & 0xF0) == 0xE0)
			{
				length = 3;
				value = lead & 0x0F;
			}
			else if ((lead & 0xF8) == 0xF0)
			{
				length = 4;
				value = lead & 0x07;
			}
			else
			{
				codepoint = lead;
				return 1;
			}

			if (index + length > text.size())
			{
				codepoint = lead;
				return 1;
			}

			for (size_t i = 1; i < length; ++i)
			{
				const auto cont = static_cast<unsigned char>(text[index + i]);
				if ((cont & 0xC0) != 0x80)
				{
					codepoint = lead;
					return 1;
				}
				value = (value << 6) | (cont & 0x3F);
			}

			codepoint = value;
			return length;
		}

		// Return the terminal display width of a Unicode code point: 0 for combining or control characters, 2 for East-Asian wide
		// or fullwidth characters, otherwise 1.
		inline int codepoint_width(char32_t codepoint) noexcept
		{
			if (codepoint == 0) return 0;
			if (codepoint < 32 || (codepoint >= 0x7F && codepoint < 0xA0)) return 0;
			if ((codepoint >= 0x0300 && codepoint <= 0x036F) || (codepoint >= 0x1AB0 && codepoint <= 0x1AFF)
				|| (codepoint >= 0x1DC0 && codepoint <= 0x1DFF) || (codepoint >= 0x20D0 && codepoint <= 0x20FF)
				|| (codepoint >= 0xFE20 && codepoint <= 0xFE2F))
				return 0;
			if ((codepoint >= 0x1100 && codepoint <= 0x115F) || codepoint == 0x2329 || codepoint == 0x232A
				|| (codepoint >= 0x2E80 && codepoint <= 0xA4CF && codepoint != 0x303F)
				|| (codepoint >= 0xAC00 && codepoint <= 0xD7A3) || (codepoint >= 0xF900 && codepoint <= 0xFAFF)
				|| (codepoint >= 0xFE10 && codepoint <= 0xFE19) || (codepoint >= 0xFE30 && codepoint <= 0xFE6F)
				|| (codepoint >= 0xFF00 && codepoint <= 0xFF60) || (codepoint >= 0xFFE0 && codepoint <= 0xFFE6)
				|| (codepoint >= 0x1F300 && codepoint <= 0x1F64F) || (codepoint >= 0x1F900 && codepoint <= 0x1F9FF)
				|| (codepoint >= 0x20000 && codepoint <= 0x3FFFD))
				return 2;
			return 1;
		}

		// Return the terminal display width of a UTF-8 string.
		inline size_t display_width(std::string_view text)
		{
			size_t width = 0;
			size_t index = 0;
			while (index < text.size())
			{
				char32_t codepoint = 0;
				const auto size = decode_utf8(text, index, codepoint);
				width += static_cast<size_t>(codepoint_width(codepoint));
				index += size;
			}
			return width;
		}

		// Split cell text on `\n` and drop `\r`.
		inline std::vector<std::string> split_lines(const std::string& text)
		{
			std::vector<std::string> lines;
			std::string current;
			for (char ch : text)
			{
				if (ch == '\n')
				{
					lines.push_back(current);
					current.clear();
				}
				else if (ch != '\r')
				{
					current.push_back(ch);
				}
			}
			lines.push_back(current);
			return lines;
		}

		// Align `text` in a field of `width` columns, with one space of horizontal padding.
		// Apply `highlight` to non-empty text after measuring its unstyled display width.
		inline std::string pad_line(std::string_view text, size_t width, ESpecialCellHighlight highlight, EAlign align)
		{
			const auto text_width = display_width(text);
			const auto min_used = PADDING_X + text_width;
			size_t left_spaces = PADDING_X;
			size_t right_spaces = 0;
			if (min_used < width)
			{
				const auto remaining = width - min_used;
				const auto extra = remaining > PADDING_X ? remaining - PADDING_X : 0;
				const auto right_pad = remaining > PADDING_X ? PADDING_X : remaining;
				switch (align)
				{
				case EAlign::LEFT: right_spaces = extra + right_pad; break;
				case EAlign::CENTER:
				{
					const auto left_extra = extra / 2;
					left_spaces = PADDING_X + left_extra;
					right_spaces = (extra - left_extra) + right_pad;
					break;
				}
				case EAlign::RIGHT:
					left_spaces = PADDING_X + extra;
					right_spaces = right_pad;
					break;
				}
			}

			std::string out(left_spaces, ' ');
			if (!text.empty())
			{
				switch (highlight)
				{
				case ESpecialCellHighlight::BOLD:	   out += "\033[1m"; break;
				case ESpecialCellHighlight::UNDERLINE: out += "\033[4m"; break;
				case ESpecialCellHighlight::NONE:	   break;
				}
			}
			out.append(text);
			if (!text.empty() && highlight != ESpecialCellHighlight::NONE) out += "\033[0m";
			out.append(right_spaces, ' ');
			return out;
		}

		// Convert one cell value to display text.
		inline std::string cell_text(const CellData& cell)
		{
			if (!cell.has_value()) return {};
			return std::visit(
				[](const auto& value) -> std::string
				{
					using T = std::decay_t<decltype(value)>;
					if constexpr (std::is_same_v<T, bool>)
					{
						return value ? "true" : "false";
					}
					else if constexpr (std::is_same_v<T, const char*>)
					{
						return value == nullptr ? std::string{} : std::string(value);
					}
					else if constexpr (std::is_same_v<T, std::string>)
					{
						return value;
					}
					else if constexpr (std::is_same_v<T, std::string_view>)
					{
						return std::string(value);
					}
					else
					{
						std::ostringstream out;
						out << value;
						return out.str();
					}
				},
				*cell);
		}

		// Evaluate a lazy row, or return the stored eager row.
		inline VectorData materialize_row(const Vector1D& row)
		{
			if (std::holds_alternative<VectorData>(row)) return std::get<VectorData>(row);
			return std::get<std::function<VectorData()>>(row)();
		}

		// Evaluate every stored row.
		inline std::vector<VectorData> materialize(const Vector2D& data)
		{
			std::vector<VectorData> rows;
			rows.reserve(data.size());
			for (const Vector1D& row : data) rows.emplace_back(materialize_row(row));
			return rows;
		}

		// Turn one data row into origin cells, treating `nullopt` as a colspan continuation.
		inline void expand_row(const VectorData& row, size_t row_index, Grid& grid)
		{
			size_t col = 0;
			for (size_t i = 0; i < row.size(); ++i)
			{
				if (row[i].has_value())
				{
					Cell cell;
					cell.text = cell_text(row[i]);
					cell.row = row_index;
					cell.col = col;
					grid.cells.push_back(std::move(cell));
				}
				else
				{
					if (grid.cells.empty() || grid.cells.back().row != row_index)
						throw Error("tablo: colspan starts with no previous cell");
					++grid.cells.back().col_span;
				}
				++col;
			}
			grid.col_count = std::max(col, grid.col_count);
		}

		// Turn 1D column data into origin cells, treating `nullopt` as a rowspan continuation.
		inline void expand_column(const VectorData& data, Grid& grid)
		{
			grid.row_count = data.size();
			grid.col_count = data.empty() ? 0 : 1;
			for (size_t row = 0; row < data.size(); ++row)
			{
				if (data[row].has_value())
				{
					Cell cell;
					cell.text = cell_text(data[row]);
					cell.row = row;
					cell.col = 0;
					grid.cells.push_back(std::move(cell));
				}
				else
				{
					if (grid.cells.empty()) throw Error("tablo: rowspan starts with no previous cell");
					++grid.cells.back().row_span;
				}
			}
		}

		// Add empty cells so every row has the same column count.
		inline void pad_jagged_rows(Grid& grid)
		{
			std::vector<size_t> row_width(grid.row_count, 0);
			for (const Cell& cell : grid.cells)
			{
				const auto end = cell.col + cell.col_span;
				row_width[cell.row] = std::max(end, row_width[cell.row]);
			}

			for (size_t row = 0; row < grid.row_count; ++row)
			{
				while (row_width[row] < grid.col_count)
				{
					Cell cell;
					cell.row = row;
					cell.col = row_width[row];
					grid.cells.push_back(std::move(cell));
					++row_width[row];
				}
			}
		}

		// Fill the occupancy grid so each slot points at its origin cell.
		inline void index_origins(Grid& grid)
		{
			grid.origin.assign(grid.row_count, std::vector<size_t>(grid.col_count, static_cast<size_t>(-1)));
			for (size_t i = 0; i < grid.cells.size(); ++i)
			{
				const Cell& cell = grid.cells[i];
				for (size_t r = 0; r < cell.row_span; ++r)
				{
					for (size_t c = 0; c < cell.col_span; ++c) grid.origin[cell.row + r][cell.col + c] = i;
				}
			}
		}

		// Build a grid from 2D data.
		inline Grid make_grid(const std::vector<VectorData>& data)
		{
			Grid grid;
			grid.row_count = data.size();
			for (size_t row = 0; row < data.size(); ++row) expand_row(data[row], row, grid);
			if (grid.row_count == 0 || grid.col_count == 0) return {};
			pad_jagged_rows(grid);
			index_origins(grid);
			return grid;
		}

		// Build a grid from 1D data using the selected direction.
		inline Grid make_grid(const VectorData& data, EDirection direction)
		{
			if (data.empty()) return {};
			if (direction == EDirection::COLUMN)
			{
				Grid grid;
				expand_column(data, grid);
				index_origins(grid);
				return grid;
			}

			Grid grid;
			grid.row_count = 1;
			expand_row(data, 0, grid);
			if (grid.col_count == 0) return {};
			index_origins(grid);
			return grid;
		}

		// Return true when the cell occupies the given row and column.
		inline bool cell_covers(const Cell& cell, size_t row, size_t col) noexcept
		{
			return row >= cell.row && row < cell.row + cell.row_span && col >= cell.col && col < cell.col + cell.col_span;
		}

		// Return true when the origin cell covers a flagged special row or column.
		inline bool cell_is_special(const Grid& grid, const Settings& settings, const Cell& cell) noexcept
		{
			const ESpecialCellsFlag flags = settings.get_special_cells();
			if (grid.row_count > 0 && has_flag(flags, ESpecialCellsFlag::FIRST_ROW) && cell_covers(cell, 0, cell.col))
				return true;
			if (grid.row_count > 0 && has_flag(flags, ESpecialCellsFlag::LAST_ROW)
				&& cell_covers(cell, grid.row_count - 1, cell.col))
				return true;
			if (grid.col_count > 0 && has_flag(flags, ESpecialCellsFlag::FIRST_COL) && cell_covers(cell, cell.row, 0))
				return true;
			if (grid.col_count > 0 && has_flag(flags, ESpecialCellsFlag::LAST_COL)
				&& cell_covers(cell, cell.row, grid.col_count - 1))
				return true;
			return false;
		}

		// Return the origin cell that owns the given grid slot.
		inline const Cell& origin_cell(const Grid& grid, size_t row, size_t col) { return grid.cells[grid.origin[row][col]]; }

		// Return true when the cell at this slot continues into the next row.
		inline bool vertical_span_crosses(const Grid& grid, size_t row, size_t col) noexcept
		{
			if (row + 1 >= grid.row_count) return false;
			const Cell& cell = origin_cell(grid, row, col);
			return cell.row + cell.row_span > row + 1;
		}

		// Return true when the cell at this slot continues into the next column.
		inline bool horizontal_span_crosses(const Grid& grid, size_t row, size_t col) noexcept
		{
			if (col + 1 >= grid.col_count) return false;
			const Cell& cell = origin_cell(grid, row, col);
			return cell.col + cell.col_span > col + 1;
		}

		// Return true when a horizontal separator under `row` should be emitted.
		inline bool separator_drawn(const Grid& grid, const Settings& settings, size_t row)
		{
			if (!has_flag(settings.get_table_border(), EBorderFlag::INSIDE_Y)) return false;
			if (row + 1 >= grid.row_count) return false;
			for (size_t col = 0; col < grid.col_count; ++col)
			{
				if (!vertical_span_crosses(grid, row, col)) return true;
			}
			return false;
		}

		// Return true when a horizontal rule exists at this border row and column.
		inline bool horizontal_rule_present(const Grid& grid, const Settings& settings, size_t border_row, size_t col)
		{
			const EBorderFlag flags = settings.get_table_border();
			if (border_row == 0) return has_flag(flags, EBorderFlag::TOP_Y);
			if (border_row == grid.row_count) return has_flag(flags, EBorderFlag::BOTTOM_Y);
			if (!has_flag(flags, EBorderFlag::INSIDE_Y)) return false;
			return !vertical_span_crosses(grid, border_row - 1, col);
		}

		// Return true when a vertical rule exists at this border column and row.
		inline bool vertical_rule_present(const Grid& grid, const Settings& settings, size_t border_col, size_t row)
		{
			const EBorderFlag flags = settings.get_table_border();
			if (border_col == 0) return has_flag(flags, EBorderFlag::LEFT_X);
			if (border_col == grid.col_count) return has_flag(flags, EBorderFlag::RIGHT_X);
			if (!has_flag(flags, EBorderFlag::INSIDE_X)) return false;
			return !horizontal_span_crosses(grid, row, border_col - 1);
		}

		// Return true when the border settings reserve a vertical slot at this column edge.
		inline bool vertical_slot_present(const Grid& grid, const Settings& settings, size_t border_col)
		{
			const EBorderFlag flags = settings.get_table_border();
			if (border_col == 0) return has_flag(flags, EBorderFlag::LEFT_X);
			if (border_col == grid.col_count) return has_flag(flags, EBorderFlag::RIGHT_X);
			return has_flag(flags, EBorderFlag::INSIDE_X);
		}

		// Return 0, 1, or 2 for a missing, single, or double horizontal rule.
		inline int horizontal_rule_weight(const Grid& grid, const Settings& settings, size_t border_row, size_t col)
		{
			if (!horizontal_rule_present(grid, settings, border_row, col)) return 0;

			const ESpecialCellsFlag flags = settings.get_special_cells();
			bool doubled = false;
			if (grid.row_count > 1 && border_row == 1 && has_flag(flags, ESpecialCellsFlag::FIRST_ROW)) doubled = true;
			if (grid.row_count > 1 && border_row + 1 == grid.row_count && has_flag(flags, ESpecialCellsFlag::LAST_ROW))
				doubled = true;
			return doubled ? 2 : 1;
		}

		// Return 0, 1, or 2 for a missing, single, or double vertical rule.
		inline int vertical_rule_weight(const Grid& grid, const Settings& settings, size_t border_col, size_t row)
		{
			if (!vertical_rule_present(grid, settings, border_col, row)) return 0;

			const ESpecialCellsFlag flags = settings.get_special_cells();
			bool doubled = false;
			if (grid.col_count > 1 && border_col == 1 && has_flag(flags, ESpecialCellsFlag::FIRST_COL)) doubled = true;
			if (grid.col_count > 1 && border_col + 1 == grid.col_count && has_flag(flags, ESpecialCellsFlag::LAST_COL))
				doubled = true;
			return doubled ? 2 : 1;
		}

		// Score how well a candidate box glyph matches the requested arm weights.
		inline int glyph_score(int want_left,
			int want_right,
			int want_up,
			int want_down,
			int got_left,
			int got_right,
			int got_up,
			int got_down) noexcept
		{
			int score = 0;
			const int want[4] = {want_left, want_right, want_up, want_down};
			const int got[4] = {got_left, got_right, got_up, got_down};
			for (int i = 0; i < 4; ++i)
			{
				if (want[i] == got[i]) score += 4;
				else if (want[i] != 0 && got[i] != 0) score += 1;
				else if (want[i] == 0 && got[i] != 0) score -= 6;
				else score -= 3;
				if (want[i] < 2 && got[i] == 2) score -= 2;
			}
			return score;
		}

		// Pick the CP437 junction glyph for the four arm weights.
		inline const char* box_glyph(int left, int right, int up, int down) noexcept
		{
			struct Glyph
			{
				const char* text;
				int left;
				int right;
				int up;
				int down;
			};

			static constexpr Glyph GLYPHS[] = {{"─", 1, 1, 0, 0},
				{"│", 0, 0, 1, 1},
				{"┌", 0, 1, 0, 1},
				{"┐", 1, 0, 0, 1},
				{"└", 0, 1, 1, 0},
				{"┘", 1, 0, 1, 0},
				{"├", 0, 1, 1, 1},
				{"┤", 1, 0, 1, 1},
				{"┬", 1, 1, 0, 1},
				{"┴", 1, 1, 1, 0},
				{"┼", 1, 1, 1, 1},
				{"═", 2, 2, 0, 0},
				{"║", 0, 0, 2, 2},
				{"╔", 0, 2, 0, 2},
				{"╗", 2, 0, 0, 2},
				{"╚", 0, 2, 2, 0},
				{"╝", 2, 0, 2, 0},
				{"╠", 0, 2, 2, 2},
				{"╣", 2, 0, 2, 2},
				{"╦", 2, 2, 0, 2},
				{"╩", 2, 2, 2, 0},
				{"╬", 2, 2, 2, 2},
				{"╒", 0, 2, 0, 1},
				{"╓", 0, 1, 0, 2},
				{"╕", 2, 0, 0, 1},
				{"╖", 1, 0, 0, 2},
				{"╘", 0, 2, 1, 0},
				{"╙", 0, 1, 2, 0},
				{"╛", 2, 0, 1, 0},
				{"╜", 1, 0, 2, 0},
				{"╞", 0, 2, 1, 1},
				{"╟", 0, 1, 2, 2},
				{"╡", 2, 0, 1, 1},
				{"╢", 1, 0, 2, 2},
				{"╤", 2, 2, 0, 1},
				{"╥", 1, 1, 0, 2},
				{"╧", 2, 2, 1, 0},
				{"╨", 1, 1, 2, 0},
				{"╪", 2, 2, 1, 1},
				{"╫", 1, 1, 2, 2}};

			if (left == 0 && right == 0 && up == 0 && down == 0) return " ";
			if (up == 0 && down == 0) return (left == 2 || right == 2) ? "═" : "─";
			if (left == 0 && right == 0) return (up == 2 || down == 2) ? "║" : "│";
			if (left == 0 && right != 0 && up == 0 && down == 0) return right == 2 ? "═" : "─";
			if (right == 0 && left != 0 && up == 0 && down == 0) return left == 2 ? "═" : "─";
			if (up == 0 && down != 0 && left == 0 && right == 0) return down == 2 ? "║" : "│";
			if (down == 0 && up != 0 && left == 0 && right == 0) return up == 2 ? "║" : "│";

			if (up != 0 && down != 0 && up != down)
			{
				const int vert = up > down ? up : down;
				up = vert;
				down = vert;
			}

			const char* best = "┼";
			int best_score = -1000;
			for (const Glyph& glyph : GLYPHS)
			{
				const int score = glyph_score(left, right, up, down, glyph.left, glyph.right, glyph.up, glyph.down);
				if (score > best_score)
				{
					best_score = score;
					best = glyph.text;
				}
			}
			return best;
		}

		// Return the widest display line of a cell, excluding padding.
		inline size_t cell_content_width(const Cell& cell)
		{
			size_t width = 0;
			for (const std::string& line : split_lines(cell.text))
			{
				const auto line_width = display_width(line);
				width = std::max(line_width, width);
			}
			return width;
		}

		// Return the drawn width of a cell, including spanned columns and skipped inner rules.
		inline size_t spanned_width(const Layout& layout, const Settings& settings, const Cell& cell)
		{
			size_t width = 0;
			for (size_t i = 0; i < cell.col_span; ++i) width += layout.col_width[cell.col + i];
			if (has_flag(settings.get_table_border(), EBorderFlag::INSIDE_X) && cell.col_span > 0) width += cell.col_span - 1;
			return width;
		}

		// Compute column widths from cell content and colspan.
		inline void compute_col_widths(const Grid& grid, const Settings& settings, Layout& layout)
		{
			layout.col_width.assign(grid.col_count, PADDING_X * 2);
			for (const Cell& cell : grid.cells)
			{
				if (cell.col_span != 1) continue;
				const auto needed = cell_content_width(cell) + (PADDING_X * 2);
				layout.col_width[cell.col] = std::max(needed, layout.col_width[cell.col]);
			}

			for (const Cell& cell : grid.cells)
			{
				if (cell.col_span <= 1) continue;
				const auto needed = cell_content_width(cell) + (PADDING_X * 2);
				const auto available = spanned_width(layout, settings, cell);
				if (needed > available) layout.col_width[cell.col + cell.col_span - 1] += needed - available;
			}
		}

		// Return the visual line index of a cell slice inside a possibly rowspaned cell.
		inline size_t visual_offset(
			const Grid& grid, const Layout& layout, const Settings& settings, const Cell& cell, size_t row, size_t line)
		{
			size_t offset = 0;
			for (size_t r = cell.row; r < row; ++r)
			{
				offset += layout.row_height[r];
				if (separator_drawn(grid, settings, r)) ++offset;
			}
			return offset + line;
		}

		// Split cell text and compute each row height, expanding rowspan cells when needed.
		inline void compute_row_heights(const Grid& grid, const Settings& settings, Layout& layout)
		{
			layout.cell_lines.resize(grid.cells.size());
			layout.row_height.assign(grid.row_count, 1);

			for (size_t i = 0; i < grid.cells.size(); ++i)
			{
				layout.cell_lines[i] = split_lines(grid.cells[i].text);
				if (grid.cells[i].row_span == 1 && layout.cell_lines[i].size() > layout.row_height[grid.cells[i].row])
					layout.row_height[grid.cells[i].row] = layout.cell_lines[i].size();
			}

			for (size_t i = 0; i < grid.cells.size(); ++i)
			{
				const Cell& cell = grid.cells[i];
				if (cell.row_span <= 1) continue;

				size_t available = 0;
				for (size_t r = 0; r < cell.row_span; ++r)
				{
					available += layout.row_height[cell.row + r];
					if (r + 1 < cell.row_span && separator_drawn(grid, settings, cell.row + r)) ++available;
				}
				if (layout.cell_lines[i].size() > available)
					layout.row_height[cell.row + cell.row_span - 1] += layout.cell_lines[i].size() - available;
			}
		}

		// Append the junction glyph for one border intersection.
		inline void append_junction(
			std::string& out, const Grid& grid, const Settings& settings, size_t border_row, size_t border_col)
		{
			int left = 0;
			int right = 0;
			int up = 0;
			int down = 0;

			if (border_col > 0) left = horizontal_rule_weight(grid, settings, border_row, border_col - 1);
			if (border_col < grid.col_count) right = horizontal_rule_weight(grid, settings, border_row, border_col);
			if (border_row > 0) up = vertical_rule_weight(grid, settings, border_col, border_row - 1);
			if (border_row < grid.row_count) down = vertical_rule_weight(grid, settings, border_col, border_row);

			if (up == 0 && down == 0)
			{
				if (vertical_slot_present(grid, settings, border_col) && (left != 0 || right != 0))
					out += (left == 2 || right == 2) ? "═" : "─";
				return;
			}
			out += box_glyph(left, right, up, down);
		}

		// Append the horizontal rule glyphs for one column.
		inline void append_horizontal_rule(
			std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t border_row, size_t col)
		{
			const int weight = horizontal_rule_weight(grid, settings, border_row, col);
			const char* glyph = weight == 2 ? "═" : "─";
			if (weight == 0) glyph = " ";
			for (size_t i = 0; i < layout.col_width[col]; ++i) out += glyph;
		}

		// Append one visual line of a cell.
		inline void append_cell_slice(std::string& out,
			const Grid& grid,
			const Settings& settings,
			const Layout& layout,
			size_t row,
			size_t col,
			size_t line)
		{
			const Cell& cell = origin_cell(grid, row, col);
			const auto index = grid.origin[row][col];
			const auto offset = visual_offset(grid, layout, settings, cell, row, line);
			const std::string empty;
			const std::string& txt = offset < layout.cell_lines[index].size() ? layout.cell_lines[index][offset] : empty;
			const ESpecialCellHighlight highlight
				= cell_is_special(grid, settings, cell) ? settings.get_special_cell_highlight() : ESpecialCellHighlight::NONE;
			const EAlign align = settings.get_align(static_cast<int>(cell.col));
			out += pad_line(txt, spanned_width(layout, settings, cell), highlight, align);
		}

		// Draw a top or bottom outer border line.
		inline void draw_horizontal_border(
			std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t border_row)
		{
			bool any_rule = false;
			for (size_t col = 0; col < grid.col_count; ++col)
			{
				if (horizontal_rule_present(grid, settings, border_row, col)) any_rule = true;
			}
			const EBorderFlag flags = settings.get_table_border();
			const bool left_x = has_flag(flags, EBorderFlag::LEFT_X);
			const bool right_x = has_flag(flags, EBorderFlag::RIGHT_X);
			if (!any_rule && !left_x && !right_x) return;

			for (size_t col = 0; col <= grid.col_count; ++col)
			{
				append_junction(out, grid, settings, border_row, col);
				if (col < grid.col_count) append_horizontal_rule(out, grid, settings, layout, border_row, col);
			}
			out.push_back('\n');
		}

		// Draw every visual line of one table row.
		inline void draw_row_lines(std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t row)
		{
			for (size_t line = 0; line < layout.row_height[row]; ++line)
			{
				for (size_t col = 0; col <= grid.col_count; ++col)
				{
					const int weight = (row < grid.row_count) ? vertical_rule_weight(grid, settings, col, row) : 0;
					if (col == 0 || col == grid.col_count)
					{
						if (weight != 0) out += box_glyph(0, 0, weight, weight);
					}
					else if (weight != 0)
					{
						out += box_glyph(0, 0, weight, weight);
					}

					if (col < grid.col_count)
					{
						const Cell& cell = origin_cell(grid, row, col);
						if (cell.col != col) continue;
						append_cell_slice(out, grid, settings, layout, row, col, line);
					}
				}
				out.push_back('\n');
			}
		}

		// Draw the separator under a row, or the continuation of a rowspan cell.
		inline void draw_separator(std::string& out, const Grid& grid, const Settings& settings, const Layout& layout, size_t row)
		{
			if (!separator_drawn(grid, settings, row)) return;

			const size_t border_row = row + 1;
			for (size_t col = 0; col <= grid.col_count; ++col)
			{
				append_junction(out, grid, settings, border_row, col);
				if (col >= grid.col_count) continue;

				if (vertical_span_crosses(grid, row, col))
				{
					const Cell& cell = origin_cell(grid, row, col);
					if (cell.col != col) continue;
					const auto line = layout.row_height[row];
					append_cell_slice(out, grid, settings, layout, row, col, line);
				}
				else
				{
					append_horizontal_rule(out, grid, settings, layout, border_row, col);
				}
			}
			out.push_back('\n');
		}

		// Lay out the grid and return the finished table string.
		inline std::string render(const Grid& grid, const Settings& settings)
		{
			if (grid.row_count == 0 || grid.col_count == 0) return {};

			Layout layout;
			compute_col_widths(grid, settings, layout);
			compute_row_heights(grid, settings, layout);

			std::string out;
			if (has_flag(settings.get_table_border(), EBorderFlag::TOP_Y)) draw_horizontal_border(out, grid, settings, layout, 0);

			for (size_t row = 0; row < grid.row_count; ++row)
			{
				draw_row_lines(out, grid, settings, layout, row);
				if (row + 1 < grid.row_count) draw_separator(out, grid, settings, layout, row);
			}

			if (has_flag(settings.get_table_border(), EBorderFlag::BOTTOM_Y))
				draw_horizontal_border(out, grid, settings, layout, grid.row_count);

			return out;
		}

	} // namespace detail

} // namespace tablo
