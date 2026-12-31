#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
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

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers)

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

	enum class ESpecialCellsHighlight : uint8_t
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

	// Exact content width. Converts implicitly from `int`. `0` keeps content-sized columns.
	struct Fixed
	{
		int value = 0;
		// Construct a content-sized width.
		Fixed() = default;
		// Construct an exact content width from `width`.
		Fixed(int width); // NOLINT(google-explicit-constructor, hicpp-explicit-conversions)
	};

	// Grow weight used to share leftover terminal width. Must be finite and greater than 0.
	struct Flex
	{
		double value = 1.0;
		// Construct a grow weight of 1.
		Flex() = default;
		// Construct a grow weight from `weight`.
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

	private:
		// Convert an add_data index into a row position. -1 appends.
		[[nodiscard]] size_t resolve_data_index(int index) const;

		EBorderFlag table_border_ = EBorderFlag::ALL;
		ESpecialCellsFlag special_cells_ = ESpecialCellsFlag::NONE;
		ESpecialCellsHighlight special_cells_highlight_ = ESpecialCellsHighlight::BOLD;
		EDirection direction_ = EDirection::ROW;
		std::map<int, EAlign> align_{{-1, EAlign::LEFT}};
		std::map<int, CellSizeX> cell_size_x_{{-1, Fixed(0)}};
		std::map<int, EWrap> wrap_{{-1, EWrap::TRUNC_END}};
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

	namespace utils
	{
		namespace detail
		{

			// Return true when `T` can be copied as string text.
			template <typename T>
			concept Stringable = std::is_convertible_v<std::remove_cvref_t<T>, std::string_view>;

			// Return true when `T` has `first` and `second`.
			template <typename T>
			concept Pairable = requires(const T& value) {
				value.first;
				value.second;
			};

			// Iterable container of non-pair elements. String-like types are excluded.
			template <typename Container>
			concept Joinable = !Stringable<Container> && requires(Container& values) {
				std::begin(values);
				std::end(values);
				requires !Pairable<std::remove_cvref_t<decltype(*std::begin(values))>>;
			};

			// Iterable container of pair-like elements. String-like types are excluded.
			template <typename Container>
			concept PairJoinable = !Stringable<Container> && requires(Container& values) {
				std::begin(values);
				std::end(values);
				requires Pairable<std::remove_cvref_t<decltype(*std::begin(values))>>;
			};

			// Convert a separator pointer to text. `nullptr` becomes an empty string.
			inline std::string separator_text(const char* sep) { return sep == nullptr ? std::string{} : std::string(sep); }

			// Convert one join element to text.
			template <typename T> std::string join_text(const T& value)
			{
				using Value = std::remove_cvref_t<T>;
				if constexpr (std::is_same_v<Value, bool>)
				{
					return value ? "true" : "false";
				}
				else if constexpr (std::is_same_v<Value, const char*> || std::is_same_v<Value, char*>)
				{
					return value == nullptr ? std::string{} : std::string(value);
				}
				else if constexpr (std::is_same_v<Value, std::string>)
				{
					return value;
				}
				else if constexpr (std::is_convertible_v<Value, std::string_view>)
				{
					return std::string(std::string_view(value));
				}
				else
				{
					std::ostringstream out;
					out << value;
					return out.str();
				}
			}

		} // namespace detail

		// Join each element of `values` with `sep`. Default separator is ", ".
		template <detail::Joinable Container> [[nodiscard]] std::string join(const Container& values, const char* sep = ", ");

		// Join each pair as `first`, `pair_sep`, `second`, then join those items with `sep`.
		// Defaults: pair_sep ": ", sep ", ".
		template <detail::PairJoinable Container>
		[[nodiscard]] std::string join(const Container& values, const char* pair_sep = ": ", const char* sep = ", ");

	} // namespace utils

	// Pipe tag. `| render()` calls Settings::to_string().
	struct RenderTag
	{
	};
	// Return the pipe tag that renders a table string.
	RenderTag render();

	// Pipe tag. `| clone()` calls Settings::clone().
	struct CloneTag
	{
	};
	// Return the pipe tag that copies settings.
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
	Settings operator|(const Settings& settings, CloneTag tag);
	// Render the stored data to a table string through `| render()`.
	std::string operator|(const Settings& settings, RenderTag tag);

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
		// Return true when `size` is a Flex grow weight.
		bool is_flex_size(const CellSizeX& size) noexcept;
		// Return true when `size` is an exact Fixed width greater than 0.
		bool is_exact_fixed(const CellSizeX& size) noexcept;
		// Reject a negative Fixed width or a Flex weight that is not finite and greater than 0.
		void validate_cell_size_x(const CellSizeX& value);
		// Return a prefix of `text` whose display width is at most `max_width`, without splitting a wide character.
		std::string take_prefix_width(std::string_view text, size_t max_width);
		// Return a suffix of `text` whose display width is at most `max_width`, without splitting a wide character.
		std::string take_suffix_width(std::string_view text, size_t max_width);
		// Truncate one line to `width` using `TRUNC_END`, `TRUNC_START`, or `TRUNC_MIDDLE`.
		std::string trunc_line(std::string_view text, size_t width, EWrap wrap);
		// Wrap one line by display width, breaking anywhere.
		std::vector<std::string> char_wrap_line(std::string_view text, size_t width);
		// Wrap one line on spaces, breaking a long word like CHAR.
		std::vector<std::string> word_wrap_line(std::string_view text, size_t width);
		// Wrap or truncate one line to `width` using `wrap`.
		std::vector<std::string> wrap_line(std::string_view text, size_t width, EWrap wrap);
		// Wrap or truncate every `\n`-separated line of a cell.
		std::vector<std::string> wrap_cell_text(const std::string& text, size_t width, EWrap wrap);
		// Return the drawn table width, including borders and inside rules.
		size_t table_drawn_width(const Grid& grid, const Settings& settings, const Layout& layout);
		// Return true when any resolved column size is Flex.
		bool table_has_flex(const Grid& grid, const Settings& settings);
		// Grow Flex columns so the table fills `terminal_width`.
		void grow_flex_columns(const Grid& grid, const Settings& settings, Layout& layout, size_t terminal_width);
		// Return the visible display width of a rendered line, ignoring ANSI escapes.
		size_t visible_line_width(std::string_view line);
		// Return true when `line` contains only spaces and box-drawing glyphs.
		bool is_border_line(std::string_view line);
		// Copy a prefix of a rendered line whose visible width is at most `max_width`.
		std::string clip_visible_prefix(std::string_view line, size_t max_width);
		// Clip one rendered line to `terminal_width`.
		std::string clip_table_line(std::string_view line, size_t terminal_width);
		// Clip every rendered line when the table is wider than the terminal.
		std::string clip_table(std::string_view table, size_t terminal_width);
		// Split cell text on `\n` and drop `\r`.
		std::vector<std::string> split_lines(const std::string& text);
		// Align `text` in a field of `width` columns, with one space of horizontal padding.
		// Apply `highlight` to non-empty text after measuring its unstyled display width.
		std::string pad_line(std::string_view text, size_t width, ESpecialCellsHighlight highlight, EAlign align);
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
		// Compute column widths from cell content, Fixed/Flex sizes, colspan, and the terminal.
		void compute_col_widths(const Grid& grid, const Settings& settings, Layout& layout);
		// Return the visual line index of a cell slice inside a possibly rowspaned cell.
		size_t visual_offset(
			const Grid& grid, const Layout& layout, const Settings& settings, const Cell& cell, size_t row, size_t line);
		// Wrap cell text and compute each row height, expanding rowspan cells when needed.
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

	// Construct an exact content width from `width`.
	inline Fixed::Fixed(int width) : value(width) {}

	// Construct a grow weight from `weight`.
	inline Flex::Flex(double weight) : value(weight) {}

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
	inline Settings& Settings::set_special_cells_highlight(ESpecialCellsHighlight value)
	{
		special_cells_highlight_ = value;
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

	// Set content width for one column, or the table default when index is -1.
	// `nullopt` removes a column override. `nullopt` at -1 resets the default to Fixed(0).
	inline Settings& Settings::set_cell_size_x(std::optional<CellSizeX> value, int index)
	{
		if (index < -1) throw Error("tablo: set_cell_size_x index out of range");
		if (value.has_value())
		{
			detail::validate_cell_size_x(*value);
			cell_size_x_[index] = *value;
		}
		else if (index == -1) cell_size_x_[-1] = Fixed(0);
		else cell_size_x_.erase(index);
		return *this;
	}

	// Replace every column override. `nullopt` leaves that column on the table default.
	inline Settings& Settings::set_cell_size_x(const std::vector<std::optional<CellSizeX>>& values)
	{
		for (auto it = cell_size_x_.begin(); it != cell_size_x_.end();)
		{
			if (it->first >= 0) it = cell_size_x_.erase(it);
			else ++it;
		}
		int index = 0;
		for (const std::optional<CellSizeX>& value : values)
		{
			if (value.has_value())
			{
				detail::validate_cell_size_x(*value);
				cell_size_x_[index] = *value;
			}
			++index;
		}
		return *this;
	}

	// Set wrap for one column, or the table default when index is -1.
	// `nullopt` removes a column override. `nullopt` at -1 resets the default to TRUNC_END.
	inline Settings& Settings::set_wrap(std::optional<EWrap> value, int index)
	{
		if (index < -1) throw Error("tablo: set_wrap index out of range");
		if (value.has_value()) wrap_[index] = *value;
		else if (index == -1) wrap_[-1] = EWrap::TRUNC_END;
		else wrap_.erase(index);
		return *this;
	}

	// Replace every column override. `nullopt` leaves that column on the table default.
	inline Settings& Settings::set_wrap(const std::vector<std::optional<EWrap>>& values)
	{
		for (auto it = wrap_.begin(); it != wrap_.end();)
		{
			if (it->first >= 0) it = wrap_.erase(it);
			else ++it;
		}
		int index = 0;
		for (const std::optional<EWrap>& value : values)
		{
			if (value.has_value()) wrap_[index] = *value;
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
	inline ESpecialCellsHighlight Settings::get_special_cells_highlight() const noexcept { return special_cells_highlight_; }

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

	// Return the content width for a column, or the table default when index is -1.
	inline CellSizeX Settings::get_cell_size_x(int index) const
	{
		if (index < -1) throw Error("tablo: get_cell_size_x index out of range");
		if (index >= 0)
		{
			const auto found = cell_size_x_.find(index);
			if (found != cell_size_x_.end()) return found->second;
		}
		const auto fallback = cell_size_x_.find(-1);
		if (fallback != cell_size_x_.end()) return fallback->second;
		return Fixed(0);
	}

	// Return the wrap mode for a column, or the table default when index is -1.
	inline EWrap Settings::get_wrap(int index) const
	{
		if (index < -1) throw Error("tablo: get_wrap index out of range");
		if (index >= 0)
		{
			const auto found = wrap_.find(index);
			if (found != wrap_.end()) return found->second;
		}
		const auto fallback = wrap_.find(-1);
		if (fallback != wrap_.end()) return fallback->second;
		return EWrap::TRUNC_END;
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

	namespace utils
	{

		// Join each element of `values` with `sep`. Default separator is ", ".
		template <detail::Joinable Container> inline std::string join(const Container& values, const char* sep)
		{
			const std::string separator = detail::separator_text(sep);
			std::string out;
			bool first = true;
			for (const auto& value : values)
			{
				if (!first) out += separator;
				first = false;
				out += detail::join_text(value);
			}
			return out;
		}

		// Join each pair as `first`, `pair_sep`, `second`, then join those items with `sep`.
		// Defaults: pair_sep ": ", sep ", ".
		template <detail::PairJoinable Container>
		inline std::string join(const Container& values, const char* pair_sep, const char* sep)
		{
			const std::string pair_separator = detail::separator_text(pair_sep);
			const std::string separator = detail::separator_text(sep);
			std::string out;
			bool first = true;
			for (const auto& value : values)
			{
				if (!first) out += separator;
				first = false;
				out += detail::join_text(value.first);
				out += pair_separator;
				out += detail::join_text(value.second);
			}
			return out;
		}

	} // namespace utils

	// Return the pipe tag that renders a table string.
	inline RenderTag render() { return {}; }

	// Return the pipe tag that copies settings.
	inline CloneTag clone() { return {}; }

	// Append one eager or lazy row through `|`.
	inline Settings& operator|(Settings& settings, const Vector1D& data) { return settings.add_data(data); }

	// Append every row of 2D table data through `|`.
	inline Settings& operator|(Settings& settings, const Vector2D& data) { return settings.add_data(data); }

	// Combine the given table rules with the current border-rule flags through `|`.
	inline Settings& operator|(Settings& settings, EBorderFlag value) { return settings.add_table_border(value); }

	// Combine the given flags with the current special-cell flags through `|`.
	inline Settings& operator|(Settings& settings, ESpecialCellsFlag value) { return settings.add_special_cells(value); }

	// Set how special cells are highlighted through `|`.
	inline Settings& operator|(Settings& settings, ESpecialCellsHighlight value)
	{
		return settings.set_special_cells_highlight(value);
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

	// Set the default table content width through `|`.
	inline Settings& operator|(Settings& settings, CellSizeX value) { return settings.set_cell_size_x(value); }

	// Replace every column content-width override through `|`.
	inline Settings& operator|(Settings& settings, const std::vector<std::optional<CellSizeX>>& values)
	{
		return settings.set_cell_size_x(values);
	}

	// Set the default table wrap through `|`.
	inline Settings& operator|(Settings& settings, EWrap value) { return settings.set_wrap(value); }

	// Replace every column wrap override through `|`.
	inline Settings& operator|(Settings& settings, const std::vector<std::optional<EWrap>>& values)
	{
		return settings.set_wrap(values);
	}

	// Return a copy of the settings through `| clone()`.
	inline Settings operator|(const Settings& settings, CloneTag /* tag */) { return settings.clone(); }

	// Render the stored data to a table string through `| render()`.
	inline std::string operator|(const Settings& settings, RenderTag /* tag */) { return settings.to_string(); }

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

		// Return true when `size` is a Flex grow weight.
		inline bool is_flex_size(const CellSizeX& size) noexcept { return std::holds_alternative<Flex>(size); }

		// Return true when `size` is an exact Fixed width greater than 0.
		inline bool is_exact_fixed(const CellSizeX& size) noexcept
		{
			const auto* fixed = std::get_if<Fixed>(&size);
			return fixed != nullptr && fixed->value > 0;
		}

		// Reject a negative Fixed width or a Flex weight that is not finite and greater than 0.
		inline void validate_cell_size_x(const CellSizeX& value)
		{
			if (const auto* fixed = std::get_if<Fixed>(&value))
			{
				if (fixed->value < 0) throw Error("tablo: cell_size_x Fixed value must be >= 0");
				return;
			}
			const auto& flex = std::get<Flex>(value);
			if (!std::isfinite(flex.value) || flex.value <= 0.0)
				throw Error("tablo: cell_size_x Flex value must be finite and > 0");
		}

		// Return a prefix of `text` whose display width is at most `max_width`, without splitting a wide character.
		inline std::string take_prefix_width(std::string_view text, size_t max_width)
		{
			std::string out;
			size_t width = 0;
			size_t index = 0;
			while (index < text.size())
			{
				char32_t codepoint = 0;
				const auto size = decode_utf8(text, index, codepoint);
				const auto next = static_cast<size_t>(codepoint_width(codepoint));
				if (width + next > max_width) break;
				out.append(text.substr(index, size));
				width += next;
				index += size;
			}
			return out;
		}

		// Return a suffix of `text` whose display width is at most `max_width`, without splitting a wide character.
		inline std::string take_suffix_width(std::string_view text, size_t max_width)
		{
			std::vector<std::pair<size_t, size_t>> parts;
			size_t index = 0;
			while (index < text.size())
			{
				char32_t codepoint = 0;
				const auto size = decode_utf8(text, index, codepoint);
				parts.emplace_back(index, size);
				index += size;
			}

			size_t width = 0;
			size_t start = text.size();
			for (size_t i = parts.size(); i > 0; --i)
			{
				char32_t codepoint = 0;
				decode_utf8(text, parts[i - 1].first, codepoint);
				const auto next = static_cast<size_t>(codepoint_width(codepoint));
				if (width + next > max_width) break;
				width += next;
				start = parts[i - 1].first;
			}
			return std::string(text.substr(start));
		}

		// Truncate one line to `width` using `TRUNC_END`, `TRUNC_START`, or `TRUNC_MIDDLE`.
		inline std::string trunc_line(std::string_view text, size_t width, EWrap wrap)
		{
			if (display_width(text) <= width) return std::string(text);
			if (width == 0) return {};
			if (width < 3)
			{
				if (wrap == EWrap::TRUNC_START) return take_suffix_width(text, width);
				return take_prefix_width(text, width);
			}

			switch (wrap)
			{
			case EWrap::TRUNC_START: return std::string("...") + take_suffix_width(text, width - 3);
			case EWrap::TRUNC_MIDDLE:
			{
				const auto leftover = width - 3;
				const auto left = leftover / 2;
				const auto right = leftover - left;
				return take_prefix_width(text, left) + "..." + take_suffix_width(text, right);
			}
			case EWrap::TRUNC_END:
			case EWrap::WORD:
			case EWrap::CHAR:	   return take_prefix_width(text, width - 3) + "...";
			}
			return take_prefix_width(text, width - 3) + "...";
		}

		// Wrap one line by display width, breaking anywhere.
		inline std::vector<std::string> char_wrap_line(std::string_view text, size_t width)
		{
			std::vector<std::string> lines;
			if (text.empty() || width == 0)
			{
				lines.emplace_back(width == 0 ? std::string{} : std::string(text));
				if (width == 0) lines.back().clear();
				return lines;
			}

			std::string current;
			size_t current_width = 0;
			size_t index = 0;
			while (index < text.size())
			{
				char32_t codepoint = 0;
				const auto size = decode_utf8(text, index, codepoint);
				const auto next = static_cast<size_t>(codepoint_width(codepoint));
				if (!current.empty() && current_width + next > width)
				{
					lines.push_back(current);
					current.clear();
					current_width = 0;
				}
				current.append(text.substr(index, size));
				current_width += next;
				index += size;
			}
			lines.push_back(current);
			return lines;
		}

		// Wrap one line on spaces, breaking a long word like CHAR.
		inline std::vector<std::string> word_wrap_line(std::string_view text, size_t width)
		{
			std::vector<std::string> lines;
			if (text.empty() || width == 0)
			{
				lines.emplace_back();
				return lines;
			}

			std::string current;
			size_t start = 0;
			while (start <= text.size())
			{
				const auto space = text.find(' ', start);
				const auto end = space == std::string_view::npos ? text.size() : space;
				const auto word = text.substr(start, end - start);
				if (!word.empty())
				{
					const auto word_width = display_width(word);
					if (word_width > width)
					{
						if (!current.empty())
						{
							lines.push_back(current);
							current.clear();
						}
						auto broken = char_wrap_line(word, width);
						if (!broken.empty())
						{
							current = broken.back();
							broken.pop_back();
							lines.insert(lines.end(), broken.begin(), broken.end());
						}
					}
					else if (current.empty()) current = std::string(word);
					else if (display_width(current) + 1 + word_width <= width)
					{
						current.push_back(' ');
						current.append(word);
					}
					else
					{
						lines.push_back(current);
						current = std::string(word);
					}
				}
				if (space == std::string_view::npos) break;
				start = space + 1;
			}
			if (!current.empty() || lines.empty()) lines.push_back(current);
			return lines;
		}

		// Wrap or truncate one line to `width` using `wrap`.
		inline std::vector<std::string> wrap_line(std::string_view text, size_t width, EWrap wrap)
		{
			switch (wrap)
			{
			case EWrap::WORD:		  return word_wrap_line(text, width);
			case EWrap::CHAR:		  return char_wrap_line(text, width);
			case EWrap::TRUNC_END:
			case EWrap::TRUNC_START:
			case EWrap::TRUNC_MIDDLE: return {trunc_line(text, width, wrap)};
			}
			return {trunc_line(text, width, EWrap::TRUNC_END)};
		}

		// Wrap or truncate every `\n`-separated line of a cell.
		inline std::vector<std::string> wrap_cell_text(const std::string& text, size_t width, EWrap wrap)
		{
			std::vector<std::string> lines;
			for (const std::string& line : split_lines(text))
			{
				auto wrapped = wrap_line(line, width, wrap);
				lines.insert(lines.end(), wrapped.begin(), wrapped.end());
			}
			if (lines.empty()) lines.emplace_back();
			return lines;
		}

		// Return the drawn table width, including borders and inside rules.
		inline size_t table_drawn_width(const Grid& grid, const Settings& settings, const Layout& layout)
		{
			size_t width = 0;
			for (const size_t col_width : layout.col_width) width += col_width;
			const EBorderFlag flags = settings.get_table_border();
			if (has_flag(flags, EBorderFlag::LEFT_X)) ++width;
			if (has_flag(flags, EBorderFlag::RIGHT_X)) ++width;
			if (has_flag(flags, EBorderFlag::INSIDE_X) && grid.col_count > 0) width += grid.col_count - 1;
			return width;
		}

		// Return true when any resolved column size is Flex.
		inline bool table_has_flex(const Grid& grid, const Settings& settings)
		{
			for (size_t col = 0; col < grid.col_count; ++col)
			{
				if (is_flex_size(settings.get_cell_size_x(static_cast<int>(col)))) return true;
			}
			return false;
		}

		// Grow Flex columns so the table fills `terminal_width`.
		inline void grow_flex_columns(const Grid& grid, const Settings& settings, Layout& layout, size_t terminal_width)
		{
			const auto current = table_drawn_width(grid, settings, layout);
			if (current >= terminal_width) return;

			std::vector<size_t> flex_cols;
			double total_weight = 0.0;
			for (size_t col = 0; col < grid.col_count; ++col)
			{
				const CellSizeX size = settings.get_cell_size_x(static_cast<int>(col));
				if (!is_flex_size(size)) continue;
				flex_cols.push_back(col);
				total_weight += std::get<Flex>(size).value;
			}
			if (flex_cols.empty() || total_weight <= 0.0) return;

			const auto leftover = terminal_width - current;
			std::vector<double> fractions(flex_cols.size(), 0.0);
			size_t assigned = 0;
			for (size_t i = 0; i < flex_cols.size(); ++i)
			{
				const double weight = std::get<Flex>(settings.get_cell_size_x(static_cast<int>(flex_cols[i]))).value;
				const double exact = static_cast<double>(leftover) * weight / total_weight;
				const auto whole = static_cast<size_t>(exact);
				layout.col_width[flex_cols[i]] += whole;
				fractions[i] = exact - static_cast<double>(whole);
				assigned += whole;
			}

			auto remain = leftover - assigned;
			while (remain > 0)
			{
				size_t best = 0;
				for (size_t i = 1; i < fractions.size(); ++i)
				{
					if (fractions[i] > fractions[best]) best = i;
				}
				++layout.col_width[flex_cols[best]];
				fractions[best] = -1.0;
				--remain;
			}
		}

		// Return the visible display width of a rendered line, ignoring ANSI escapes.
		inline size_t visible_line_width(std::string_view line)
		{
			size_t width = 0;
			size_t index = 0;
			while (index < line.size())
			{
				if (line[index] == '\033' && index + 1 < line.size() && line[index + 1] == '[')
				{
					index += 2;
					while (index < line.size() && line[index] != 'm') ++index;
					if (index < line.size()) ++index;
					continue;
				}
				char32_t codepoint = 0;
				const auto size = decode_utf8(line, index, codepoint);
				width += static_cast<size_t>(codepoint_width(codepoint));
				index += size;
			}
			return width;
		}

		// Return true when `line` contains only spaces and box-drawing glyphs.
		inline bool is_border_line(std::string_view line)
		{
			size_t index = 0;
			while (index < line.size())
			{
				if (line[index] == '\033' && index + 1 < line.size() && line[index + 1] == '[')
				{
					index += 2;
					while (index < line.size() && line[index] != 'm') ++index;
					if (index < line.size()) ++index;
					continue;
				}
				char32_t codepoint = 0;
				const auto size = decode_utf8(line, index, codepoint);
				if (codepoint != U' ' && (codepoint < 0x2500 || codepoint > 0x257F)) return false;
				index += size;
			}
			return true;
		}

		// Copy a prefix of a rendered line whose visible width is at most `max_width`.
		inline std::string clip_visible_prefix(std::string_view line, size_t max_width)
		{
			std::string out;
			size_t width = 0;
			size_t index = 0;
			while (index < line.size())
			{
				if (line[index] == '\033' && index + 1 < line.size() && line[index + 1] == '[')
				{
					const auto start = index;
					index += 2;
					while (index < line.size() && line[index] != 'm') ++index;
					if (index < line.size()) ++index;
					out.append(line.substr(start, index - start));
					continue;
				}
				char32_t codepoint = 0;
				const auto size = decode_utf8(line, index, codepoint);
				const auto next = static_cast<size_t>(codepoint_width(codepoint));
				if (width + next > max_width) break;
				out.append(line.substr(index, size));
				width += next;
				index += size;
			}
			return out;
		}

		// Clip one rendered line to `terminal_width`.
		inline std::string clip_table_line(std::string_view line, size_t terminal_width)
		{
			if (visible_line_width(line) <= terminal_width) return std::string(line);
			if (is_border_line(line))
			{
				const auto keep = terminal_width >= 3 ? terminal_width - 3 : terminal_width;
				return clip_visible_prefix(line, keep);
			}
			if (terminal_width < 3) return clip_visible_prefix(line, terminal_width);
			return clip_visible_prefix(line, terminal_width - 3) + "...";
		}

		// Clip every rendered line when the table is wider than the terminal.
		inline std::string clip_table(std::string_view table, size_t terminal_width)
		{
			std::string out;
			size_t start = 0;
			while (start <= table.size())
			{
				const auto end = table.find('\n', start);
				const auto line = end == std::string_view::npos ? table.substr(start) : table.substr(start, end - start);
				if (end == std::string_view::npos && line.empty() && start == table.size()) break;
				out += clip_table_line(line, terminal_width);
				if (end == std::string_view::npos) break;
				out.push_back('\n');
				start = end + 1;
			}
			return out;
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
		inline std::string pad_line(std::string_view text, size_t width, ESpecialCellsHighlight highlight, EAlign align)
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
				case ESpecialCellsHighlight::BOLD:		out += "\033[1m"; break;
				case ESpecialCellsHighlight::UNDERLINE: out += "\033[4m"; break;
				case ESpecialCellsHighlight::NONE:		break;
				}
			}
			out.append(text);
			if (!text.empty() && highlight != ESpecialCellsHighlight::NONE) out += "\033[0m";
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
		// NOLINTNEXTLINE(readability-function-cognitive-complexity)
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

		// Compute column widths from cell content, Fixed/Flex sizes, colspan, and the terminal.
		inline void compute_col_widths(const Grid& grid, const Settings& settings, Layout& layout)
		{
			layout.col_width.assign(grid.col_count, PADDING_X * 2);
			for (const Cell& cell : grid.cells)
			{
				if (cell.col_span != 1) continue;
				const auto needed = cell_content_width(cell) + (PADDING_X * 2);
				layout.col_width[cell.col] = std::max(needed, layout.col_width[cell.col]);
			}

			for (size_t col = 0; col < grid.col_count; ++col)
			{
				const CellSizeX size = settings.get_cell_size_x(static_cast<int>(col));
				if (!is_exact_fixed(size)) continue;
				layout.col_width[col] = static_cast<size_t>(std::get<Fixed>(size).value) + (PADDING_X * 2);
			}

			for (const Cell& cell : grid.cells)
			{
				if (cell.col_span <= 1) continue;
				const auto needed = cell_content_width(cell) + (PADDING_X * 2);
				const auto available = spanned_width(layout, settings, cell);
				if (needed <= available) continue;

				size_t grow_col = cell.col + cell.col_span;
				for (size_t i = cell.col_span; i > 0; --i)
				{
					const size_t col = cell.col + i - 1;
					if (!is_exact_fixed(settings.get_cell_size_x(static_cast<int>(col))))
					{
						grow_col = col;
						break;
					}
				}
				if (grow_col < cell.col + cell.col_span) layout.col_width[grow_col] += needed - available;
			}

			if (!table_has_flex(grid, settings)) return;

			const TerminalSize terminal = get_terminal_size();
			if (terminal.width == 0 && terminal.height == 0) throw Error("tablo: Flex requires a known terminal size");
			if (terminal.width > 0) grow_flex_columns(grid, settings, layout, terminal.width);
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

		// Wrap cell text and compute each row height, expanding rowspan cells when needed.
		inline void compute_row_heights(const Grid& grid, const Settings& settings, Layout& layout)
		{
			layout.cell_lines.resize(grid.cells.size());
			layout.row_height.assign(grid.row_count, 1);

			for (size_t i = 0; i < grid.cells.size(); ++i)
			{
				const Cell& cell = grid.cells[i];
				const auto drawn = spanned_width(layout, settings, cell);
				const auto content_width = drawn > (PADDING_X * 2) ? drawn - (PADDING_X * 2) : 0;
				const EWrap wrap = settings.get_wrap(static_cast<int>(cell.col));
				layout.cell_lines[i] = wrap_cell_text(cell.text, content_width, wrap);
				if (cell.row_span == 1 && layout.cell_lines[i].size() > layout.row_height[cell.row])
					layout.row_height[cell.row] = layout.cell_lines[i].size();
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
			const ESpecialCellsHighlight highlight
				= cell_is_special(grid, settings, cell) ? settings.get_special_cells_highlight() : ESpecialCellsHighlight::NONE;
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

			const TerminalSize terminal = get_terminal_size();
			if (terminal.width > 0) return clip_table(out, terminal.width);
			return out;
		}

	} // namespace detail

} // namespace tablo

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers)