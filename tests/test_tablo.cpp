#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <tablo.hpp>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>

namespace
{

	void enable_utf8()
	{
#ifdef _WIN32
		SetConsoleOutputCP(CP_UTF8);
#endif
	}

	struct utf8_setup
	{
		utf8_setup() { enable_utf8(); }
	};

	const utf8_setup g_utf8_setup{};

} // namespace

TEST_CASE("empty data renders an empty string")
{
	tablo::Vector2D empty;
	CHECK(tablo::Settings{}.add_data(empty).to_string() == "");
}

TEST_CASE("2D grid uses single-line borders")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	CHECK(tablo::Settings{}.add_data(simple).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");
}

TEST_CASE("border flags can hide rules")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::NONE).add_data(simple).to_string()
		  == " aa  b \n"
			 " c   d \n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::OUTSIDE).add_data(simple).to_string()
		  == "┌───────┐\n"
			 "│ aa  b │\n"
			 "│ c   d │\n"
			 "└───────┘\n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::INSIDE_X).add_data(simple).to_string()
		  == " aa │ b \n"
			 " c  │ d \n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::INSIDE_Y).add_data(simple).to_string()
		  == " aa  b \n"
			 "───────\n"
			 " c   d \n");

	CHECK(tablo::Settings{}
			  .set_table_border(tablo::EBorderFlag::INSIDE_X | tablo::EBorderFlag::OUTSIDE)
			  .add_data(simple)
			  .to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::LEFT_X).add_data(simple).to_string()
		  == "│ aa  b \n"
			 "│ c   d \n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::RIGHT_X).add_data(simple).to_string()
		  == " aa  b │\n"
			 " c   d │\n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::TOP_Y).add_data(simple).to_string()
		  == "───────\n"
			 " aa  b \n"
			 " c   d \n");

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::BOTTOM_Y).add_data(simple).to_string()
		  == " aa  b \n"
			 " c   d \n"
			 "───────\n");
}

TEST_CASE("1D data follows direction")
{
	tablo::VectorData row = {"1", "2", "3"};

	CHECK(tablo::add_data(row).to_string()
		  == "┌───┬───┬───┐\n"
			 "│ 1 │ 2 │ 3 │\n"
			 "└───┴───┴───┘\n");

	CHECK(tablo::add_data(row).set_direction(tablo::EDirection::COLUMN).to_string()
		  == "┌───┐\n"
			 "│ 1 │\n"
			 "├───┤\n"
			 "│ 2 │\n"
			 "├───┤\n"
			 "│ 3 │\n"
			 "└───┘\n");
}

TEST_CASE("nullopt continues the previous cell")
{
	tablo::Vector2D span = {tablo::VectorData{"Name", "Value", std::nullopt}, tablo::VectorData{"pi", "3.14", "approx"}};
	CHECK(tablo::Settings{}.add_data(span).to_string()
		  == "┌──────┬───────────────┐\n"
			 "│ Name │ Value         │\n"
			 "├──────┼──────┬────────┤\n"
			 "│ pi   │ 3.14 │ approx │\n"
			 "└──────┴──────┴────────┘\n");

	tablo::VectorData rowspan = {"A", std::nullopt, "B"};
	CHECK(tablo::add_data(rowspan).set_direction(tablo::EDirection::COLUMN).to_string()
		  == "┌───┐\n"
			 "│ A │\n"
			 "│   │\n"
			 "├───┤\n"
			 "│ B │\n"
			 "└───┘\n");

	tablo::VectorData row_span = {"Name", std::nullopt, "Z"};
	CHECK(tablo::add_data(row_span).to_string()
		  == "┌──────┬───┐\n"
			 "│ Name │ Z │\n"
			 "└──────┴───┘\n");
}

TEST_CASE("special cell flags use only the inner edge")
{
	tablo::Vector2D ab12 = {tablo::VectorData{"A", "B"}, tablo::VectorData{"1", "2"}};

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .set_special_cells_highlight(tablo::ESpecialCellsHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_COL)
			  .set_special_cells_highlight(tablo::ESpecialCellsHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::LAST_ROW)
			  .set_special_cells_highlight(tablo::ESpecialCellsHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::LAST_COL)
			  .set_special_cells_highlight(tablo::ESpecialCellsHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");
}

TEST_CASE("special cells highlight with bold by default")
{
	tablo::Vector2D ab12 = {tablo::VectorData{"A", "B"}, tablo::VectorData{"1", "2"}};

	CHECK(tablo::Settings{}.get_special_cells_highlight() == tablo::ESpecialCellsHighlight::BOLD);
	CHECK(tablo::Settings{}.get_special_cells() == tablo::ESpecialCellsFlag::NONE);

	CHECK(tablo::Settings{}.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ \033[1mA\033[0m │ \033[1mB\033[0m │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .set_special_cells_highlight(tablo::ESpecialCellsHighlight::UNDERLINE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ \033[4mA\033[0m │ \033[4mB\033[0m │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsFlag::FIRST_COL)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ \033[1mA\033[0m ║ \033[1mB\033[0m │\n"
			 "╞═══╬═══╡\n"
			 "│ \033[1m1\033[0m ║ 2 │\n"
			 "└───╨───┘\n");

	tablo::VectorData one_row = {"1", "2", "3"};
	CHECK(tablo::Settings{}.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(one_row).to_string()
		  == "┌───┬───┬───┐\n"
			 "│ \033[1m1\033[0m │ \033[1m2\033[0m │ \033[1m3\033[0m │\n"
			 "└───┴───┴───┘\n");

	tablo::Vector2D multiline = {tablo::VectorData{"a\nb", ""}, tablo::VectorData{"c", "d"}};
	CHECK(tablo::Settings{}.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(multiline).to_string()
		  == "┌───┬───┐\n"
			 "│ \033[1ma\033[0m │   │\n"
			 "│ \033[1mb\033[0m │   │\n"
			 "╞═══╪═══╡\n"
			 "│ c │ d │\n"
			 "└───┴───┘\n");
}

TEST_CASE("add flag methods OR onto the current value")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	tablo::Vector2D ab12 = {tablo::VectorData{"A", "B"}, tablo::VectorData{"1", "2"}};

	CHECK(tablo::Settings{}.get_table_border() == tablo::EBorderFlag::ALL);
	CHECK(tablo::Settings{}.add_table_border(tablo::EBorderFlag::OUTSIDE).get_table_border() == tablo::EBorderFlag::ALL);
	CHECK(tablo::Settings{}.add_table_border(tablo::EBorderFlag::NONE).get_table_border() == tablo::EBorderFlag::ALL);

	CHECK(tablo::Settings{}
			  .set_table_border(tablo::EBorderFlag::NONE)
			  .add_table_border(tablo::EBorderFlag::OUTSIDE)
			  .get_table_border()
		  == tablo::EBorderFlag::OUTSIDE);
	CHECK(tablo::Settings{}
			  .set_table_border(tablo::EBorderFlag::NONE)
			  .add_table_border(tablo::EBorderFlag::OUTSIDE)
			  .add_data(simple)
			  .to_string()
		  == "┌───────┐\n"
			 "│ aa  b │\n"
			 "│ c   d │\n"
			 "└───────┘\n");

	CHECK(tablo::Settings{}
			  .set_table_border(tablo::EBorderFlag::OUTSIDE)
			  .add_table_border(tablo::EBorderFlag::INSIDE_X)
			  .get_table_border()
		  == (tablo::EBorderFlag::OUTSIDE | tablo::EBorderFlag::INSIDE_X));

	CHECK(tablo::Settings{}.add_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).get_special_cells()
		  == tablo::ESpecialCellsFlag::FIRST_ROW);
	CHECK(tablo::Settings{}
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_COL)
			  .get_special_cells()
		  == (tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsFlag::FIRST_COL));
	CHECK(tablo::Settings{}
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_COL)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ \033[1mA\033[0m ║ \033[1mB\033[0m │\n"
			 "╞═══╬═══╡\n"
			 "│ \033[1m1\033[0m ║ 2 │\n"
			 "└───╨───┘\n");
}

TEST_CASE("set flag methods replace the current value")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};

	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::NONE).get_table_border() == tablo::EBorderFlag::NONE);
	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::OUTSIDE).get_table_border() == tablo::EBorderFlag::OUTSIDE);
	CHECK(tablo::Settings{}.set_table_border(tablo::EBorderFlag::NONE).add_data(simple).to_string()
		  == " aa  b \n"
			 " c   d \n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsFlag::FIRST_COL)
			  .set_special_cells(tablo::ESpecialCellsFlag::NONE)
			  .get_special_cells()
		  == tablo::ESpecialCellsFlag::NONE);
	CHECK(tablo::Settings{}
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .set_special_cells(tablo::ESpecialCellsFlag::LAST_COL)
			  .get_special_cells()
		  == tablo::ESpecialCellsFlag::LAST_COL);
}

TEST_CASE("jagged rows are padded")
{
	tablo::Vector2D jagged = {tablo::VectorData{"A", "B"}, tablo::VectorData{"C"}};
	CHECK(tablo::Settings{}.add_data(jagged).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "├───┼───┤\n"
			 "│ C │   │\n"
			 "└───┴───┘\n");
}

TEST_CASE("add_data appends rows")
{
	tablo::VectorData first = {"aa", "b"};
	tablo::VectorData second = {"c", "d"};
	CHECK(tablo::Settings{}.add_data(first).add_data(second).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");

	tablo::Vector2D block = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	CHECK(tablo::add_data(block).to_string() == tablo::Settings{}.add_data(first).add_data(second).to_string());
}

TEST_CASE("add_data inserts rows at index")
{
	tablo::VectorData first = {"aa", "b"};
	tablo::VectorData second = {"c", "d"};
	tablo::VectorData third = {"ee", "f"};

	CHECK(tablo::Settings{}.add_data(second).add_data(first, 0).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");

	CHECK(tablo::Settings{}.add_data(first).add_data(third).add_data(second, 1).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "├────┼───┤\n"
			 "│ ee │ f │\n"
			 "└────┴───┘\n");

	tablo::Vector2D middle = {tablo::VectorData{"c", "d"}, tablo::VectorData{"ee", "f"}};
	CHECK(tablo::Settings{}.add_data(first).add_data(tablo::VectorData{"gg", "h"}).add_data(middle, 1).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "├────┼───┤\n"
			 "│ ee │ f │\n"
			 "├────┼───┤\n"
			 "│ gg │ h │\n"
			 "└────┴───┘\n");

	CHECK(tablo::Settings{}.add_data(first).add_data(second, -1).to_string()
		  == tablo::Settings{}.add_data(first).add_data(second).to_string());
	CHECK(tablo::Settings{}.add_data(first).add_data(second, 1).to_string()
		  == tablo::Settings{}.add_data(first).add_data(second).to_string());
}

TEST_CASE("add_data rejects out-of-range index")
{
	tablo::VectorData row = {"aa", "b"};
	CHECK_THROWS_AS((void)tablo::Settings{}.add_data(row, -2), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.add_data(row, 1), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.add_data(row).add_data(row, 2), tablo::Error);
}

TEST_CASE("invalid spans throw")
{
	tablo::Vector2D leading = {tablo::VectorData{std::nullopt, "x"}};
	CHECK_THROWS_AS((void)tablo::Settings{}.add_data(leading).to_string(), tablo::Error);

	CHECK_THROWS_AS(
		(void)tablo::add_data(tablo::VectorData{std::nullopt, "A"}).set_direction(tablo::EDirection::COLUMN).to_string(),
		tablo::Error);
}

TEST_CASE("embedded newlines and wide characters keep column alignment")
{
	tablo::Vector2D news = {tablo::VectorData{"a\nb", "c"}};
	CHECK(tablo::Settings{}.add_data(news).to_string()
		  == "┌───┬───┐\n"
			 "│ a │ c │\n"
			 "│ b │   │\n"
			 "└───┴───┘\n");

	tablo::Vector2D wide = {tablo::VectorData{"表", "x"}};
	CHECK(tablo::Settings{}.add_data(wide).to_string()
		  == "┌────┬───┐\n"
			 "│ 表 │ x │\n"
			 "└────┴───┘\n");
}

TEST_CASE("clone copies settings independently")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	tablo::Settings original;
	original.set_table_border(tablo::EBorderFlag::OUTSIDE)
		.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
		.set_special_cells_highlight(tablo::ESpecialCellsHighlight::UNDERLINE)
		.set_direction(tablo::EDirection::COLUMN)
		.add_data(simple);

	tablo::Settings copy = original.clone();
	CHECK(copy.get_table_border() == original.get_table_border());
	CHECK(copy.get_special_cells() == original.get_special_cells());
	CHECK(copy.get_special_cells_highlight() == original.get_special_cells_highlight());
	CHECK(copy.get_direction() == original.get_direction());
	CHECK(copy.to_string() == original.to_string());

	copy.set_table_border(tablo::EBorderFlag::NONE)
		.set_special_cells(tablo::ESpecialCellsFlag::NONE)
		.set_special_cells_highlight(tablo::ESpecialCellsHighlight::NONE)
		.set_direction(tablo::EDirection::ROW)
		.add_data(tablo::VectorData{"x"});

	CHECK(original.get_table_border() == tablo::EBorderFlag::OUTSIDE);
	CHECK(original.get_special_cells() == tablo::ESpecialCellsFlag::FIRST_ROW);
	CHECK(original.get_special_cells_highlight() == tablo::ESpecialCellsHighlight::UNDERLINE);
	CHECK(original.get_direction() == tablo::EDirection::COLUMN);
	CHECK(original.to_string()
		  == "┌───────┐\n"
			 "│ \033[4maa\033[0m  \033[4mb\033[0m │\n"
			 "│ c   d │\n"
			 "└───────┘\n");
}

TEST_CASE("typed cells render with default conversion")
{
	const std::string owned = "zinc";
	const std::string_view view = "spare";
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty", "Ready", "Note", "Tag"},
		tablo::VectorData{"washer", 24, true, owned, view},
		tablo::VectorData{"bolt", 12, false, "bin 4", std::string_view("new")}};

	CHECK(tablo::Settings{}.add_data(rows).to_string()
		  == "┌────────┬─────┬───────┬───────┬───────┐\n"
			 "│ Item   │ Qty │ Ready │ Note  │ Tag   │\n"
			 "├────────┼─────┼───────┼───────┼───────┤\n"
			 "│ washer │ 24  │ true  │ zinc  │ spare │\n"
			 "├────────┼─────┼───────┼───────┼───────┤\n"
			 "│ bolt   │ 12  │ false │ bin 4 │ new   │\n"
			 "└────────┴─────┴───────┴───────┴───────┘\n");
}

TEST_CASE("numeric cell types use decimal text")
{
	const tablo::VectorData values = {1, 2.5, 3.5F, std::size_t{4}, std::uint32_t{5}};
	CHECK(tablo::add_data(values).to_string()
		  == "┌───┬─────┬─────┬───┬───┐\n"
			 "│ 1 │ 2.5 │ 3.5 │ 4 │ 5 │\n"
			 "└───┴─────┴─────┴───┴───┘\n");
}

TEST_CASE("function rows refresh on each render")
{
	int qty = 12;
	bool ready = false;
	std::string note = "bin 4";

	tablo::Settings settings;
	settings.add_data(tablo::VectorData{"Item", "Qty", "Ready", "Note"})
		.add_data(tablo::VectorData{"washer", 24, true, std::string("zinc")})
		.add_data([&]() -> tablo::VectorData { return {"bolt", qty, ready, note}; });

	CHECK(settings.to_string()
		  == "┌────────┬─────┬───────┬───────┐\n"
			 "│ Item   │ Qty │ Ready │ Note  │\n"
			 "├────────┼─────┼───────┼───────┤\n"
			 "│ washer │ 24  │ true  │ zinc  │\n"
			 "├────────┼─────┼───────┼───────┤\n"
			 "│ bolt   │ 12  │ false │ bin 4 │\n"
			 "└────────┴─────┴───────┴───────┘\n");

	qty = 24;
	ready = true;
	note = "restocked";

	CHECK(settings.to_string()
		  == "┌────────┬─────┬───────┬───────────┐\n"
			 "│ Item   │ Qty │ Ready │ Note      │\n"
			 "├────────┼─────┼───────┼───────────┤\n"
			 "│ washer │ 24  │ true  │ zinc      │\n"
			 "├────────┼─────┼───────┼───────────┤\n"
			 "│ bolt   │ 24  │ true  │ restocked │\n"
			 "└────────┴─────┴───────┴───────────┘\n");
}

TEST_CASE("mixed eager and lazy rows render together")
{
	int count = 1;
	tablo::Vector1D lazy = std::function<tablo::VectorData()>{[&]() -> tablo::VectorData { return {"n", count}; }};
	tablo::Vector2D rows = {tablo::VectorData{"k", "v"}, lazy};

	CHECK(tablo::add_data(rows).to_string()
		  == "┌───┬───┐\n"
			 "│ k │ v │\n"
			 "├───┼───┤\n"
			 "│ n │ 1 │\n"
			 "└───┴───┘\n");

	count = 8;
	CHECK(tablo::add_data(rows).to_string()
		  == "┌───┬───┐\n"
			 "│ k │ v │\n"
			 "├───┼───┤\n"
			 "│ n │ 8 │\n"
			 "└───┴───┘\n");
}

TEST_CASE("lazy 1D data follows column direction")
{
	tablo::Settings settings;
	settings.set_direction(tablo::EDirection::COLUMN)
		.add_data(std::function<tablo::VectorData()>{[] { return tablo::VectorData{"1", "2", "3"}; }});

	CHECK(settings.to_string()
		  == "┌───┐\n"
			 "│ 1 │\n"
			 "├───┤\n"
			 "│ 2 │\n"
			 "├───┤\n"
			 "│ 3 │\n"
			 "└───┘\n");
}

TEST_CASE("pipe appends rows and renders")
{
	tablo::VectorData first = {"aa", "b"};
	tablo::VectorData second = {"c", "d"};
	tablo::Vector2D block = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};

	tablo::Settings piped;
	CHECK((piped | first | second | tablo::render())
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");

	tablo::Settings appended;
	CHECK((appended | first | second | tablo::render()) == tablo::Settings{}.add_data(first).add_data(second).to_string());

	tablo::Settings from_block;
	CHECK((from_block | block | tablo::render()) == tablo::add_data(block).to_string());
}

TEST_CASE("pipe appends lazy rows")
{
	int status = 1;
	tablo::Settings settings;
	settings | tablo::VectorData{"status"} | [&]() -> tablo::VectorData { return {status}; };
	settings | [&]() { return tablo::VectorData{status + 1}; };
	CHECK((settings | tablo::render())
		  == "┌────────┐\n"
			 "│ status │\n"
			 "├────────┤\n"
			 "│ 1      │\n"
			 "├────────┤\n"
			 "│ 2      │\n"
			 "└────────┘\n");

	status = 4;
	CHECK((settings | tablo::render())
		  == "┌────────┐\n"
			 "│ status │\n"
			 "├────────┤\n"
			 "│ 4      │\n"
			 "├────────┤\n"
			 "│ 5      │\n"
			 "└────────┘\n");
}

TEST_CASE("pipe flags call add methods")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	tablo::Vector2D ab12 = {tablo::VectorData{"A", "B"}, tablo::VectorData{"1", "2"}};

	tablo::Settings borders;
	borders | tablo::EBorderFlag::INSIDE_Y | tablo::EBorderFlag::BOTTOM_Y;
	CHECK(borders.get_table_border()
		  == tablo::Settings{}
			  .add_table_border(tablo::EBorderFlag::INSIDE_Y)
			  .add_table_border(tablo::EBorderFlag::BOTTOM_Y)
			  .get_table_border());
	CHECK(borders.get_table_border() == tablo::EBorderFlag::ALL);

	tablo::Settings added;
	added.set_table_border(tablo::EBorderFlag::NONE);
	added | tablo::EBorderFlag::INSIDE_Y | tablo::EBorderFlag::BOTTOM_Y | simple;
	CHECK(added.get_table_border() == (tablo::EBorderFlag::INSIDE_Y | tablo::EBorderFlag::BOTTOM_Y));
	CHECK((added | tablo::render())
		  == " aa  b \n"
			 "───────\n"
			 " c   d \n"
			 "───────\n");

	tablo::Settings special;
	special | tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsFlag::FIRST_COL | ab12;
	CHECK(special.get_special_cells()
		  == tablo::Settings{}
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .add_special_cells(tablo::ESpecialCellsFlag::FIRST_COL)
			  .get_special_cells());
	CHECK((special | tablo::render())
		  == "┌───╥───┐\n"
			 "│ \033[1mA\033[0m ║ \033[1mB\033[0m │\n"
			 "╞═══╬═══╡\n"
			 "│ \033[1m1\033[0m ║ 2 │\n"
			 "└───╨───┘\n");
}

TEST_CASE("pipe exclusive settings call set methods")
{
	tablo::VectorData row = {"1", "2", "3"};
	tablo::Vector2D ab12 = {tablo::VectorData{"A", "B"}, tablo::VectorData{"1", "2"}};

	tablo::Settings highlight;
	highlight | tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsHighlight::UNDERLINE | ab12;
	CHECK(highlight.get_special_cells_highlight() == tablo::ESpecialCellsHighlight::UNDERLINE);
	CHECK((highlight | tablo::render())
		  == tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .set_special_cells_highlight(tablo::ESpecialCellsHighlight::UNDERLINE)
			  .add_data(ab12)
			  .to_string());

	tablo::Settings direction;
	direction | row | tablo::EDirection::COLUMN;
	CHECK(direction.get_direction() == tablo::EDirection::COLUMN);
	CHECK((direction | tablo::render()) == tablo::add_data(row).set_direction(tablo::EDirection::COLUMN).to_string());
}

TEST_CASE("pipe clone copies settings independently")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	tablo::Settings original;
	original | simple | tablo::ESpecialCellsFlag::FIRST_ROW;

	tablo::Settings copy = original | tablo::clone();
	CHECK(copy.get_table_border() == original.get_table_border());
	CHECK(copy.get_special_cells() == original.get_special_cells());
	CHECK((copy | tablo::render()) == (original | tablo::render()));
	CHECK((copy | tablo::render()) == original.clone().to_string());

	copy | tablo::VectorData{"x"};
	CHECK((original | tablo::render())
		  == "┌────┬───┐\n"
			 "│ \033[1maa\033[0m │ \033[1mb\033[0m │\n"
			 "╞════╪═══╡\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");
}

TEST_CASE("default alignment is left")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};
	CHECK(tablo::Settings{}.get_align() == tablo::EAlign::LEFT);
	CHECK(tablo::Settings{}.get_align(0) == tablo::EAlign::LEFT);
	CHECK(tablo::Settings{}.add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│ A    │ 1   │\n"
			 "└──────┴─────┘\n");
}

TEST_CASE("table-wide center and right alignment")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT).add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│    A │   1 │\n"
			 "└──────┴─────┘\n");

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::CENTER).add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│  A   │  1  │\n"
			 "└──────┴─────┘\n");
}

TEST_CASE("column alignment overrides the table default")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT, 1).add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│ A    │   1 │\n"
			 "└──────┴─────┘\n");

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::CENTER).set_align(tablo::EAlign::RIGHT, 0).add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│    A │  1  │\n"
			 "└──────┴─────┘\n");

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::CENTER).set_align(tablo::EAlign::RIGHT, 0).get_align(0)
		  == tablo::EAlign::RIGHT);
	CHECK(tablo::Settings{}.set_align(tablo::EAlign::CENTER).set_align(tablo::EAlign::RIGHT, 0).get_align(1)
		  == tablo::EAlign::CENTER);
}

TEST_CASE("nullopt removes a column override and resets the default")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT, 1).set_align(std::nullopt, 1).add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│ A    │ 1   │\n"
			 "└──────┴─────┘\n");

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT).set_align(std::nullopt).get_align() == tablo::EAlign::LEFT);
	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT).set_align(std::nullopt).add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│ A    │ 1   │\n"
			 "└──────┴─────┘\n");
}

TEST_CASE("vector set_align replaces column overrides and keeps the default")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};
	const std::vector<std::optional<tablo::EAlign>> aligns = {std::nullopt, tablo::EAlign::RIGHT};

	tablo::Settings settings;
	settings.set_align(tablo::EAlign::CENTER).set_align(tablo::EAlign::RIGHT, 0).set_align(aligns);

	CHECK(settings.get_align() == tablo::EAlign::CENTER);
	CHECK(settings.get_align(0) == tablo::EAlign::CENTER);
	CHECK(settings.get_align(1) == tablo::EAlign::RIGHT);
	CHECK(settings.add_data(rows).to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│  A   │   1 │\n"
			 "└──────┴─────┘\n");
}

TEST_CASE("pipe sets alignment")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};
	const std::vector<std::optional<tablo::EAlign>> aligns = {tablo::EAlign::RIGHT, std::nullopt};

	tablo::Settings centered;
	centered | tablo::EAlign::CENTER | rows;
	CHECK(centered.get_align() == tablo::EAlign::CENTER);
	CHECK((centered | tablo::render()) == tablo::Settings{}.set_align(tablo::EAlign::CENTER).add_data(rows).to_string());

	tablo::Settings columns;
	columns | aligns | rows;
	CHECK(columns.get_align(0) == tablo::EAlign::RIGHT);
	CHECK(columns.get_align(1) == tablo::EAlign::LEFT);
	CHECK((columns | tablo::render())
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│    A │ 1   │\n"
			 "└──────┴─────┘\n");
}

TEST_CASE("colspan uses the origin column alignment")
{
	tablo::Vector2D span = {tablo::VectorData{"Name", "Value", std::nullopt}, tablo::VectorData{"pi", "3.14", "approx"}};
	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT, 1).add_data(span).to_string()
		  == "┌──────┬───────────────┐\n"
			 "│ Name │         Value │\n"
			 "├──────┼──────┬────────┤\n"
			 "│ pi   │ 3.14 │ approx │\n"
			 "└──────┴──────┴────────┘\n");
}

TEST_CASE("multiline and wide characters follow alignment")
{
	tablo::Vector2D news = {tablo::VectorData{"Name"}, tablo::VectorData{"a\nb"}};
	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT).add_data(news).to_string()
		  == "┌──────┐\n"
			 "│ Name │\n"
			 "├──────┤\n"
			 "│    a │\n"
			 "│    b │\n"
			 "└──────┘\n");

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::CENTER).add_data(news).to_string()
		  == "┌──────┐\n"
			 "│ Name │\n"
			 "├──────┤\n"
			 "│  a   │\n"
			 "│  b   │\n"
			 "└──────┘\n");

	tablo::Vector2D wide = {tablo::VectorData{"Name"}, tablo::VectorData{"表"}};
	CHECK(tablo::Settings{}.set_align(tablo::EAlign::RIGHT).add_data(wide).to_string()
		  == "┌──────┐\n"
			 "│ Name │\n"
			 "├──────┤\n"
			 "│   表 │\n"
			 "└──────┘\n");

	CHECK(tablo::Settings{}.set_align(tablo::EAlign::CENTER).add_data(wide).to_string()
		  == "┌──────┐\n"
			 "│ Name │\n"
			 "├──────┤\n"
			 "│  表  │\n"
			 "└──────┘\n");
}

TEST_CASE("1D column mode uses column 0 alignment")
{
	tablo::VectorData values = {"Name", "A"};
	CHECK(tablo::add_data(values).set_direction(tablo::EDirection::COLUMN).set_align(tablo::EAlign::RIGHT, 0).to_string()
		  == "┌──────┐\n"
			 "│ Name │\n"
			 "├──────┤\n"
			 "│    A │\n"
			 "└──────┘\n");

	CHECK(tablo::add_data(values).set_direction(tablo::EDirection::COLUMN).set_align(tablo::EAlign::RIGHT, 1).to_string()
		  == "┌──────┐\n"
			 "│ Name │\n"
			 "├──────┤\n"
			 "│ A    │\n"
			 "└──────┘\n");
}

TEST_CASE("clone copies alignment independently")
{
	tablo::Vector2D rows = {tablo::VectorData{"Item", "Qty"}, tablo::VectorData{"A", "1"}};
	tablo::Settings original;
	original.set_align(tablo::EAlign::CENTER).set_align(tablo::EAlign::RIGHT, 1).add_data(rows);

	tablo::Settings copy = original.clone();
	CHECK(copy.get_align() == tablo::EAlign::CENTER);
	CHECK(copy.get_align(1) == tablo::EAlign::RIGHT);
	CHECK(copy.to_string() == original.to_string());

	copy.set_align(tablo::EAlign::LEFT).set_align(std::nullopt, 1);
	CHECK(original.get_align() == tablo::EAlign::CENTER);
	CHECK(original.get_align(1) == tablo::EAlign::RIGHT);
	CHECK(original.to_string()
		  == "┌──────┬─────┐\n"
			 "│ Item │ Qty │\n"
			 "├──────┼─────┤\n"
			 "│  A   │   1 │\n"
			 "└──────┴─────┘\n");
}

TEST_CASE("set_align and get_align reject an index below -1")
{
	CHECK_THROWS_AS((void)tablo::Settings{}.set_align(tablo::EAlign::RIGHT, -2), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.get_align(-2), tablo::Error);
}

TEST_CASE("get_terminal_size returns 0x0 or a positive stdout size")
{
	const tablo::TerminalSize size = tablo::get_terminal_size();
	const bool unknown = size.width == 0 && size.height == 0;
	const bool known = size.width > 0 && size.height > 0;
	CHECK((unknown || known));
}

namespace
{

	size_t first_line_width(const std::string& table)
	{
		const auto end = table.find('\n');
		return end == std::string::npos ? table.size() : end;
	}

	std::string first_line(const std::string& table)
	{
		const auto end = table.find('\n');
		return end == std::string::npos ? table : table.substr(0, end);
	}

	std::vector<std::string> utf8_glyphs(std::string_view text)
	{
		std::vector<std::string> glyphs;
		for (size_t i = 0; i < text.size();)
		{
			const auto lead = static_cast<unsigned char>(text[i]);
			size_t size = 1;
			if ((lead & 0xE0) == 0xC0) size = 2;
			else if ((lead & 0xF0) == 0xE0) size = 3;
			else if ((lead & 0xF8) == 0xF0) size = 4;
			glyphs.emplace_back(text.substr(i, size));
			i += size;
		}
		return glyphs;
	}

	std::vector<size_t> border_col_widths(const std::string& table)
	{
		std::vector<size_t> widths;
		size_t current = 0;
		bool in_col = false;
		for (const std::string& glyph : utf8_glyphs(first_line(table)))
		{
			if (glyph == "─" || glyph == "═")
			{
				in_col = true;
				++current;
			}
			else if (in_col)
			{
				widths.push_back(current);
				current = 0;
				in_col = false;
			}
		}
		if (in_col) widths.push_back(current);
		return widths;
	}

	bool holds_fixed(const tablo::CellSizeX& size, int value)
	{
		return std::holds_alternative<tablo::Fixed>(size) && std::get<tablo::Fixed>(size).value == value;
	}

} // namespace

TEST_CASE("default cell_size_x is Fixed(0) and keeps content-sized columns")
{
	tablo::Vector2D simple = {tablo::VectorData{"aa", "b"}, tablo::VectorData{"c", "d"}};
	CHECK(holds_fixed(tablo::Settings{}.get_cell_size_x(), 0));
	CHECK(holds_fixed(tablo::Settings{}.get_cell_size_x(0), 0));
	CHECK(tablo::Settings{}.add_data(simple).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");
}

TEST_CASE("set_cell_size_x accepts an implicit Fixed width")
{
	tablo::Vector2D rows = {tablo::VectorData{"hi"}};
	CHECK(tablo::Settings{}.set_cell_size_x(8).add_data(rows).to_string()
		  == "┌──────────┐\n"
			 "│ hi       │\n"
			 "└──────────┘\n");
	CHECK(holds_fixed(tablo::Settings{}.set_cell_size_x(8).get_cell_size_x(), 8));
}

TEST_CASE("Fixed width truncates with the default TRUNC_END wrap")
{
	tablo::Vector2D rows = {tablo::VectorData{"hello world"}};
	CHECK(tablo::Settings{}.get_wrap() == tablo::EWrap::TRUNC_END);
	CHECK(tablo::Settings{}.set_cell_size_x(8).add_data(rows).to_string()
		  == "┌──────────┐\n"
			 "│ hello... │\n"
			 "└──────────┘\n");
}

TEST_CASE("TRUNC_START and TRUNC_MIDDLE place the ellipsis")
{
	tablo::Vector2D rows = {tablo::VectorData{"hello world"}};
	CHECK(tablo::Settings{}.set_cell_size_x(8).set_wrap(tablo::EWrap::TRUNC_START).add_data(rows).to_string()
		  == "┌──────────┐\n"
			 "│ ...world │\n"
			 "└──────────┘\n");
	CHECK(tablo::Settings{}.set_cell_size_x(8).set_wrap(tablo::EWrap::TRUNC_MIDDLE).add_data(rows).to_string()
		  == "┌──────────┐\n"
			 "│ he...rld │\n"
			 "└──────────┘\n");
}

TEST_CASE("truncation with content width below 3 clips without ellipsis")
{
	tablo::Vector2D rows = {tablo::VectorData{"hello"}};
	CHECK(tablo::Settings{}.set_cell_size_x(2).add_data(rows).to_string()
		  == "┌────┐\n"
			 "│ he │\n"
			 "└────┘\n");
}

TEST_CASE("WORD and CHAR wrap increase row height")
{
	tablo::Vector2D words = {tablo::VectorData{"the quick brown fox"}};
	CHECK(tablo::Settings{}.set_cell_size_x(10).set_wrap(tablo::EWrap::WORD).add_data(words).to_string()
		  == "┌────────────┐\n"
			 "│ the quick  │\n"
			 "│ brown fox  │\n"
			 "└────────────┘\n");

	tablo::Vector2D chars = {tablo::VectorData{"abcdefg"}};
	CHECK(tablo::Settings{}.set_cell_size_x(5).set_wrap(tablo::EWrap::CHAR).add_data(chars).to_string()
		  == "┌───────┐\n"
			 "│ abcde │\n"
			 "│ fg    │\n"
			 "└───────┘\n");
}

TEST_CASE("WORD wrap breaks a long word like CHAR")
{
	tablo::Vector2D rows = {tablo::VectorData{"abcdefg"}};
	CHECK(tablo::Settings{}.set_cell_size_x(5).set_wrap(tablo::EWrap::WORD).add_data(rows).to_string()
		  == "┌───────┐\n"
			 "│ abcde │\n"
			 "│ fg    │\n"
			 "└───────┘\n");
}

TEST_CASE("cell_size_x and wrap follow the align override rules")
{
	tablo::Vector2D rows = {tablo::VectorData{"hello world", "abcdefg"}};
	CHECK(tablo::Settings{}.set_cell_size_x(8, 0).set_wrap(tablo::EWrap::TRUNC_START, 0).add_data(rows).to_string()
		  == "┌──────────┬─────────┐\n"
			 "│ ...world │ abcdefg │\n"
			 "└──────────┴─────────┘\n");

	const std::vector<std::optional<tablo::CellSizeX>> sizes = {tablo::Fixed(8), std::nullopt};
	const std::vector<std::optional<tablo::EWrap>> wraps = {tablo::EWrap::TRUNC_START, std::nullopt};
	tablo::Settings settings;
	settings.set_cell_size_x(8).set_cell_size_x(sizes).set_wrap(wraps);
	CHECK(holds_fixed(settings.get_cell_size_x(), 8));
	CHECK(holds_fixed(settings.get_cell_size_x(0), 8));
	CHECK(holds_fixed(settings.get_cell_size_x(1), 8));

	CHECK(tablo::Settings{}.set_cell_size_x(8, 0).set_cell_size_x(std::nullopt, 0).get_cell_size_x(0).index() == 0);
	CHECK(holds_fixed(tablo::Settings{}.set_cell_size_x(8).set_cell_size_x(std::nullopt).get_cell_size_x(), 0));
	CHECK(tablo::Settings{}.set_wrap(tablo::EWrap::WORD).set_wrap(std::nullopt).get_wrap() == tablo::EWrap::TRUNC_END);
}

TEST_CASE("pipe sets CellSizeX and wrap")
{
	tablo::Vector2D rows = {tablo::VectorData{"hello world"}};
	tablo::Settings sized;
	sized | tablo::Fixed(8) | tablo::EWrap::TRUNC_START | rows;
	CHECK(holds_fixed(sized.get_cell_size_x(), 8));
	CHECK(sized.get_wrap() == tablo::EWrap::TRUNC_START);
	CHECK((sized | tablo::render())
		  == tablo::Settings{}.set_cell_size_x(8).set_wrap(tablo::EWrap::TRUNC_START).add_data(rows).to_string());

	tablo::Settings flexed;
	flexed | tablo::Flex(1);
	CHECK(std::holds_alternative<tablo::Flex>(flexed.get_cell_size_x()));
}

TEST_CASE("clone copies cell_size_x and wrap independently")
{
	tablo::Settings original;
	original.set_cell_size_x(8).set_wrap(tablo::EWrap::CHAR).set_cell_size_x(tablo::Flex(2), 1);
	tablo::Settings copy = original.clone();
	CHECK(holds_fixed(copy.get_cell_size_x(), 8));
	CHECK(copy.get_wrap() == tablo::EWrap::CHAR);
	CHECK(std::holds_alternative<tablo::Flex>(copy.get_cell_size_x(1)));

	copy.set_cell_size_x(std::nullopt).set_wrap(std::nullopt).set_cell_size_x(std::nullopt, 1);
	CHECK(holds_fixed(original.get_cell_size_x(), 8));
	CHECK(original.get_wrap() == tablo::EWrap::CHAR);
	CHECK(std::holds_alternative<tablo::Flex>(original.get_cell_size_x(1)));
}

TEST_CASE("cell_size_x and wrap reject invalid values and indexes")
{
	CHECK_THROWS_AS((void)tablo::Settings{}.set_cell_size_x(-1), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.set_cell_size_x(tablo::Flex(0)), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.set_cell_size_x(tablo::Flex(-1)), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.set_cell_size_x(tablo::Flex(std::numeric_limits<double>::infinity())), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.set_cell_size_x(8, -2), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.get_cell_size_x(-2), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.set_wrap(tablo::EWrap::WORD, -2), tablo::Error);
	CHECK_THROWS_AS((void)tablo::Settings{}.get_wrap(-2), tablo::Error);
}

TEST_CASE("Flex requires a known terminal size and can fill leftover width")
{
	tablo::Vector2D rows = {tablo::VectorData{"a", "bb"}};
	const tablo::TerminalSize terminal = tablo::get_terminal_size();
	if (terminal.width == 0 && terminal.height == 0)
	{
		CHECK_THROWS_AS((void)tablo::Settings{}.set_cell_size_x(tablo::Flex(1)).add_data(rows).to_string(), tablo::Error);
		CHECK(tablo::Settings{}.add_data(rows).to_string()
			  == "┌───┬────┐\n"
				 "│ a │ bb │\n"
				 "└───┴────┘\n");
		return;
	}

	const std::string natural = tablo::Settings{}.add_data(rows).to_string();
	const std::string flexed = tablo::Settings{}.set_cell_size_x(tablo::Flex(1)).add_data(rows).to_string();
	if (first_line_width(natural) < terminal.width) CHECK(first_line_width(flexed) == terminal.width);
	else CHECK(first_line_width(flexed) == first_line_width(natural));

	tablo::Settings weighted;
	weighted.set_cell_size_x(tablo::Flex(1), 0).set_cell_size_x(tablo::Flex(2), 1).add_data(rows);
	const std::string weighted_out = weighted.to_string();
	if (first_line_width(natural) < terminal.width)
	{
		CHECK(first_line_width(weighted_out) == terminal.width);
		const auto natural_cols = border_col_widths(natural);
		const auto flexed_cols = border_col_widths(weighted_out);
		REQUIRE(natural_cols.size() == 2);
		REQUIRE(flexed_cols.size() == 2);
		const size_t extra0 = flexed_cols[0] - natural_cols[0];
		const size_t extra1 = flexed_cols[1] - natural_cols[1];
		CHECK(extra1 >= extra0);
		CHECK(extra0 + extra1 == terminal.width - first_line_width(natural));
	}
}

TEST_CASE("a table wider than a known terminal is clipped")
{
	const tablo::TerminalSize terminal = tablo::get_terminal_size();
	if (terminal.width == 0) return;

	const int wide = static_cast<int>(terminal.width);
	const std::string bordered
		= tablo::Settings{}.set_cell_size_x(wide).add_data(tablo::VectorData{"alpha", "bravo", "charlie"}).to_string();
	CHECK(first_line_width(bordered) <= terminal.width);
	CHECK(bordered.find("...") != std::string::npos);
	CHECK(first_line(bordered).find("...") == std::string::npos);
	CHECK(first_line(bordered).find("┐") == std::string::npos);
	CHECK(first_line(bordered).find("┘") == std::string::npos);

	const std::string plain = tablo::Settings{}
								  .set_table_border(tablo::EBorderFlag::NONE)
								  .set_cell_size_x(wide)
								  .add_data(tablo::VectorData{"alpha", "bravo", "charlie"})
								  .to_string();
	CHECK(plain.find("...") != std::string::npos);
	CHECK(first_line_width(plain) <= terminal.width);
}

TEST_CASE("join concatenates container elements")
{
	const std::vector<int> empty;
	CHECK(tablo::utils::join(empty) == "");

	const std::vector<int> numbers = {1, 2, 3};
	CHECK(tablo::utils::join(numbers) == "1, 2, 3");
	CHECK(tablo::utils::join(numbers, " | ") == "1 | 2 | 3");
	CHECK(tablo::utils::join(numbers, nullptr) == "123");

	const std::array<std::string, 2> words = {"a", "b"};
	CHECK(tablo::utils::join(words) == "a, b");
	CHECK(tablo::utils::join(words, "") == "ab");

	const std::set<int> ordered = {3, 1, 2};
	CHECK(tablo::utils::join(ordered) == "1, 2, 3");

	const std::array<bool, 2> flags = {true, false};
	CHECK(tablo::utils::join(flags) == "true, false");

	const std::vector<const char*> names = {"alpha", nullptr, "bravo"};
	CHECK(tablo::utils::join(names) == "alpha, , bravo");
}

TEST_CASE("join concatenates pair containers")
{
	const std::vector<std::pair<std::string, int>> empty;
	CHECK(tablo::utils::join(empty) == "");

	const std::vector<std::pair<std::string, int>> pairs = {{"a", 1}, {"b", 2}};
	CHECK(tablo::utils::join(pairs) == "a: 1, b: 2");
	CHECK(tablo::utils::join(pairs, " = ") == "a = 1, b = 2");
	CHECK(tablo::utils::join(pairs, " = ", "; ") == "a = 1; b = 2");
	CHECK(tablo::utils::join(pairs, nullptr, nullptr) == "a1b2");

	const std::map<std::string, int> values = {{"b", 2}, {"a", 1}};
	CHECK(tablo::utils::join(values) == "a: 1, b: 2");
	CHECK(tablo::utils::join(values, ", ") == "a, 1, b, 2");
	CHECK(tablo::utils::join(values, " = ", "; ") == "a = 1; b = 2");
}
