#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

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

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::NONE).add_data(simple).to_string()
		  == " aa  b \n"
			 " c   d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::OUTSIDE).add_data(simple).to_string()
		  == "┌───────┐\n"
			 "│ aa  b │\n"
			 "│ c   d │\n"
			 "└───────┘\n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::INSIDE_X).add_data(simple).to_string()
		  == " aa │ b \n"
			 " c  │ d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::INSIDE_Y).add_data(simple).to_string()
		  == " aa  b \n"
			 "───────\n"
			 " c   d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::INSIDE_X | tablo::EBorderFlag::OUTSIDE).add_data(simple).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::LEFT_X).add_data(simple).to_string()
		  == "│ aa  b \n"
			 "│ c   d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::RIGHT_X).add_data(simple).to_string()
		  == " aa  b │\n"
			 " c   d │\n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::TOP_Y).add_data(simple).to_string()
		  == "───────\n"
			 " aa  b \n"
			 " c   d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::BOTTOM_Y).add_data(simple).to_string()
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

	CHECK(tablo::add_data(row).direction(tablo::EDirection::COLUMN).to_string()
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
	CHECK(tablo::add_data(rowspan).direction(tablo::EDirection::COLUMN).to_string()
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
			  .special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .special_cells(tablo::ESpecialCellsFlag::FIRST_COL)
			  .special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");

	CHECK(tablo::Settings{}
			  .special_cells(tablo::ESpecialCellsFlag::LAST_ROW)
			  .special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .special_cells(tablo::ESpecialCellsFlag::LAST_COL)
			  .special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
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

	CHECK(tablo::Settings{}.special_cell_highlight() == tablo::ESpecialCellHighlight::BOLD);
	CHECK(tablo::Settings{}.special_cells() == tablo::ESpecialCellsFlag::NONE);

	CHECK(tablo::Settings{}.special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ \033[1mA\033[0m │ \033[1mB\033[0m │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
			  .special_cell_highlight(tablo::ESpecialCellHighlight::UNDERLINE)
			  .add_data(ab12)
			  .to_string()
		  == "┌───┬───┐\n"
			 "│ \033[4mA\033[0m │ \033[4mB\033[0m │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}
			  .special_cells(tablo::ESpecialCellsFlag::FIRST_ROW | tablo::ESpecialCellsFlag::FIRST_COL)
			  .add_data(ab12)
			  .to_string()
		  == "┌───╥───┐\n"
			 "│ \033[1mA\033[0m ║ \033[1mB\033[0m │\n"
			 "╞═══╬═══╡\n"
			 "│ \033[1m1\033[0m ║ 2 │\n"
			 "└───╨───┘\n");

	tablo::VectorData one_row = {"1", "2", "3"};
	CHECK(tablo::Settings{}.special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(one_row).to_string()
		  == "┌───┬───┬───┐\n"
			 "│ \033[1m1\033[0m │ \033[1m2\033[0m │ \033[1m3\033[0m │\n"
			 "└───┴───┴───┘\n");

	tablo::Vector2D multiline = {tablo::VectorData{"a\nb", ""}, tablo::VectorData{"c", "d"}};
	CHECK(tablo::Settings{}.special_cells(tablo::ESpecialCellsFlag::FIRST_ROW).add_data(multiline).to_string()
		  == "┌───┬───┐\n"
			 "│ \033[1ma\033[0m │   │\n"
			 "│ \033[1mb\033[0m │   │\n"
			 "╞═══╪═══╡\n"
			 "│ c │ d │\n"
			 "└───┴───┘\n");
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

TEST_CASE("invalid spans throw")
{
	tablo::Vector2D leading = {tablo::VectorData{std::nullopt, "x"}};
	CHECK_THROWS_AS((void)tablo::Settings{}.add_data(leading).to_string(), tablo::Error);

	CHECK_THROWS_AS((void)tablo::add_data(tablo::VectorData{std::nullopt, "A"}).direction(tablo::EDirection::COLUMN).to_string(),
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
	original.table_border(tablo::EBorderFlag::OUTSIDE)
		.special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
		.special_cell_highlight(tablo::ESpecialCellHighlight::UNDERLINE)
		.direction(tablo::EDirection::COLUMN)
		.add_data(simple);

	tablo::Settings copy = original.clone();
	CHECK(copy.table_border() == original.table_border());
	CHECK(copy.special_cells() == original.special_cells());
	CHECK(copy.special_cell_highlight() == original.special_cell_highlight());
	CHECK(copy.direction() == original.direction());
	CHECK(copy.to_string() == original.to_string());

	copy.table_border(tablo::EBorderFlag::NONE)
		.special_cells(tablo::ESpecialCellsFlag::NONE)
		.special_cell_highlight(tablo::ESpecialCellHighlight::NONE)
		.direction(tablo::EDirection::ROW)
		.add_data(tablo::VectorData{"x"});

	CHECK(original.table_border() == tablo::EBorderFlag::OUTSIDE);
	CHECK(original.special_cells() == tablo::ESpecialCellsFlag::FIRST_ROW);
	CHECK(original.special_cell_highlight() == tablo::ESpecialCellHighlight::UNDERLINE);
	CHECK(original.direction() == tablo::EDirection::COLUMN);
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
	settings.direction(tablo::EDirection::COLUMN)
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
