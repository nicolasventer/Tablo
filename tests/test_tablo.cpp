#include <optional>
#include <string>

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

	utf8_setup const g_utf8_setup{};

} // namespace

TEST_CASE("empty data renders an empty string")
{
	tablo::Vector2D empty;
	CHECK(tablo::Settings{}.add_data(empty).to_string() == "");
}

TEST_CASE("2D grid uses single-line borders")
{
	tablo::Vector2D simple = {{"aa", "b"}, {"c", "d"}};
	CHECK(tablo::Settings{}.add_data(simple).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");
}

TEST_CASE("border flags can hide rules")
{
	tablo::Vector2D simple = {{"aa", "b"}, {"c", "d"}};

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
}

TEST_CASE("1D data follows direction")
{
	tablo::Vector1D row = {"1", "2", "3"};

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
	tablo::Vector2D span = {{"Name", "Value", std::nullopt}, {"pi", "3.14", "approx"}};
	CHECK(tablo::Settings{}.add_data(span).to_string()
		  == "┌──────┬───────────────┐\n"
			 "│ Name │ Value         │\n"
			 "├──────┼──────┬────────┤\n"
			 "│ pi   │ 3.14 │ approx │\n"
			 "└──────┴──────┴────────┘\n");

	tablo::Vector1D rowspan = {"A", std::nullopt, "B"};
	CHECK(tablo::add_data(rowspan).direction(tablo::EDirection::COLUMN).to_string()
		  == "┌───┐\n"
			 "│ A │\n"
			 "│   │\n"
			 "├───┤\n"
			 "│ B │\n"
			 "└───┘\n");

	tablo::Vector1D row_span = {"Name", std::nullopt, "Z"};
	CHECK(tablo::add_data(row_span).to_string()
		  == "┌──────┬───┐\n"
			 "│ Name │ Z │\n"
			 "└──────┴───┘\n");
}

TEST_CASE("double border flags use only the inner edge")
{
	tablo::Vector2D ab12 = {{"A", "B"}, {"1", "2"}};

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::FIRST_ROW).add_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::FIRST_COL).add_data(ab12).to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::LAST_ROW).add_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::LAST_COL).add_data(ab12).to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");
}

TEST_CASE("jagged rows are padded")
{
	tablo::Vector2D jagged = {{"A", "B"}, {"C"}};
	CHECK(tablo::Settings{}.add_data(jagged).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "├───┼───┤\n"
			 "│ C │   │\n"
			 "└───┴───┘\n");
}

TEST_CASE("add_data appends rows")
{
	tablo::Vector1D first = {"aa", "b"};
	tablo::Vector1D second = {"c", "d"};
	CHECK(tablo::Settings{}.add_data(first).add_data(second).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");

	tablo::Vector2D block = {{"aa", "b"}, {"c", "d"}};
	CHECK(tablo::add_data(block).to_string() == tablo::Settings{}.add_data(first).add_data(second).to_string());
}

TEST_CASE("invalid spans throw")
{
	tablo::Vector2D leading = {{std::nullopt, "x"}};
	CHECK_THROWS_AS((void)tablo::Settings{}.add_data(leading).to_string(), tablo::Error);

	CHECK_THROWS_AS((void)tablo::add_data(tablo::Vector1D{std::nullopt, "A"}).direction(tablo::EDirection::COLUMN).to_string(),
		tablo::Error);
}

TEST_CASE("embedded newlines and wide characters keep column alignment")
{
	tablo::Vector2D news = {{"a\nb", "c"}};
	CHECK(tablo::Settings{}.add_data(news).to_string()
		  == "┌───┬───┐\n"
			 "│ a │ c │\n"
			 "│ b │   │\n"
			 "└───┴───┘\n");

	tablo::Vector2D wide = {{"表", "x"}};
	CHECK(tablo::Settings{}.add_data(wide).to_string()
		  == "┌────┬───┐\n"
			 "│ 表 │ x │\n"
			 "└────┴───┘\n");
}

TEST_CASE("clone copies settings independently")
{
	tablo::Vector2D simple = {{"aa", "b"}, {"c", "d"}};
	tablo::Settings original;
	original.table_border(tablo::EBorderFlag::OUTSIDE)
		.double_border(tablo::EDoubleBorderFlag::FIRST_ROW)
		.direction(tablo::EDirection::COLUMN)
		.add_data(simple);

	tablo::Settings copy = original.clone();
	CHECK(copy.table_border() == original.table_border());
	CHECK(copy.double_border() == original.double_border());
	CHECK(copy.direction() == original.direction());
	CHECK(copy.to_string() == original.to_string());

	copy.table_border(tablo::EBorderFlag::NONE)
		.double_border(tablo::EDoubleBorderFlag::NONE)
		.direction(tablo::EDirection::ROW)
		.add_data(tablo::Vector1D{"x"});

	CHECK(original.table_border() == tablo::EBorderFlag::OUTSIDE);
	CHECK(original.double_border() == tablo::EDoubleBorderFlag::FIRST_ROW);
	CHECK(original.direction() == tablo::EDirection::COLUMN);
	CHECK(original.to_string()
		  == "┌───────┐\n"
			 "│ aa  b │\n"
			 "│ c   d │\n"
			 "└───────┘\n");
}
