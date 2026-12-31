#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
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
			  .set_special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_COL)
			  .set_special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::LAST_ROW)
			  .set_special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::LAST_COL)
			  .set_special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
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

	CHECK(tablo::Settings{}.get_special_cell_highlight() == tablo::ESpecialCellHighlight::BOLD);
	CHECK(tablo::Settings{}.get_special_cells() == tablo::ESpecialCellsFlag::NONE);

	CHECK(tablo::Settings{}.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ \033[1mA\033[0m │ \033[1mB\033[0m │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .set_special_cell_highlight(tablo::ESpecialCellHighlight::UNDERLINE)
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
		.set_special_cell_highlight(tablo::ESpecialCellHighlight::UNDERLINE)
		.set_direction(tablo::EDirection::COLUMN)
		.add_data(simple);

	tablo::Settings copy = original.clone();
	CHECK(copy.get_table_border() == original.get_table_border());
	CHECK(copy.get_special_cells() == original.get_special_cells());
	CHECK(copy.get_special_cell_highlight() == original.get_special_cell_highlight());
	CHECK(copy.get_direction() == original.get_direction());
	CHECK(copy.to_string() == original.to_string());

	copy.set_table_border(tablo::EBorderFlag::NONE)
		.set_special_cells(tablo::ESpecialCellsFlag::NONE)
		.set_special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
		.set_direction(tablo::EDirection::ROW)
		.add_data(tablo::VectorData{"x"});

	CHECK(original.get_table_border() == tablo::EBorderFlag::OUTSIDE);
	CHECK(original.get_special_cells() == tablo::ESpecialCellsFlag::FIRST_ROW);
	CHECK(original.get_special_cell_highlight() == tablo::ESpecialCellHighlight::UNDERLINE);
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
	highlight | tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellHighlight::UNDERLINE | ab12;
	CHECK(highlight.get_special_cell_highlight() == tablo::ESpecialCellHighlight::UNDERLINE);
	CHECK((highlight | tablo::render())
		  == tablo::Settings{}
			  .set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .set_special_cell_highlight(tablo::ESpecialCellHighlight::UNDERLINE)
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
