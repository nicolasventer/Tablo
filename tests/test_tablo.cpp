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
	CHECK(tablo::Settings{}.with_data(empty).to_string() == "");
}

TEST_CASE("2D grid uses single-line borders")
{
	tablo::Vector2D simple = {{"aa", "b"}, {"c", "d"}};
	CHECK(tablo::Settings{}.with_data(simple).to_string()
		  == "┌────┬───┐\n"
			 "│ aa │ b │\n"
			 "├────┼───┤\n"
			 "│ c  │ d │\n"
			 "└────┴───┘\n");
}

TEST_CASE("border flags can hide rules")
{
	tablo::Vector2D simple = {{"aa", "b"}, {"c", "d"}};

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::NONE).with_data(simple).to_string()
		  == " aa  b \n"
			 " c   d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::OUTSIDE).with_data(simple).to_string()
		  == "┌───────┐\n"
			 "│ aa  b │\n"
			 "│ c   d │\n"
			 "└───────┘\n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::INSIDE_X).with_data(simple).to_string()
		  == " aa │ b \n"
			 " c  │ d \n");

	CHECK(tablo::Settings{}.table_border(tablo::EBorderFlag::INSIDE_Y).with_data(simple).to_string()
		  == " aa  b \n"
			 "───────\n"
			 " c   d \n");
}

TEST_CASE("1D data follows direction")
{
	tablo::Vector1D row = {"1", "2", "3"};

	CHECK(tablo::with_data(row).to_string()
		  == "┌───┬───┬───┐\n"
			 "│ 1 │ 2 │ 3 │\n"
			 "└───┴───┴───┘\n");

	CHECK(tablo::with_data(row).direction(tablo::EDirection::COLUMN).to_string()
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
	CHECK(tablo::Settings{}.with_data(span).to_string()
		  == "┌──────┬───────────────┐\n"
			 "│ Name │ Value         │\n"
			 "├──────┼──────┬────────┤\n"
			 "│ pi   │ 3.14 │ approx │\n"
			 "└──────┴──────┴────────┘\n");

	tablo::Vector1D rowspan = {"A", std::nullopt, "B"};
	CHECK(tablo::with_data(rowspan).direction(tablo::EDirection::COLUMN).to_string()
		  == "┌───┐\n"
			 "│ A │\n"
			 "│   │\n"
			 "├───┤\n"
			 "│ B │\n"
			 "└───┘\n");

	tablo::Vector1D row_span = {"Name", std::nullopt, "Z"};
	CHECK(tablo::with_data(row_span).to_string()
		  == "┌──────┬───┐\n"
			 "│ Name │ Z │\n"
			 "└──────┴───┘\n");
}

TEST_CASE("double border flags use only the inner edge")
{
	tablo::Vector2D ab12 = {{"A", "B"}, {"1", "2"}};

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::FIRST_ROW).with_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::FIRST_COL).with_data(ab12).to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::LAST_ROW).with_data(ab12).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "╞═══╪═══╡\n"
			 "│ 1 │ 2 │\n"
			 "└───┴───┘\n");

	CHECK(tablo::Settings{}.double_border(tablo::EDoubleBorderFlag::LAST_COL).with_data(ab12).to_string()
		  == "┌───╥───┐\n"
			 "│ A ║ B │\n"
			 "├───╫───┤\n"
			 "│ 1 ║ 2 │\n"
			 "└───╨───┘\n");
}

TEST_CASE("jagged rows are padded")
{
	tablo::Vector2D jagged = {{"A", "B"}, {"C"}};
	CHECK(tablo::Settings{}.with_data(jagged).to_string()
		  == "┌───┬───┐\n"
			 "│ A │ B │\n"
			 "├───┼───┤\n"
			 "│ C │   │\n"
			 "└───┴───┘\n");
}

TEST_CASE("to_string_with_data matches stored 2D data")
{
	tablo::Vector2D simple = {{"aa", "b"}, {"c", "d"}};
	CHECK(tablo::to_string_with_data(simple) == tablo::Settings{}.with_data(simple).to_string());
}

TEST_CASE("invalid spans throw")
{
	tablo::Vector2D leading = {{std::nullopt, "x"}};
	CHECK_THROWS_AS((void)tablo::Settings{}.with_data(leading).to_string(), tablo::Error);

	CHECK_THROWS_AS((void)tablo::with_data(tablo::Vector1D{std::nullopt, "A"}).direction(tablo::EDirection::COLUMN).to_string(),
		tablo::Error);
}

TEST_CASE("embedded newlines and wide characters keep column alignment")
{
	tablo::Vector2D news = {{"a\nb", "c"}};
	CHECK(tablo::Settings{}.with_data(news).to_string()
		  == "┌───┬───┐\n"
			 "│ a │ c │\n"
			 "│ b │   │\n"
			 "└───┴───┘\n");

	tablo::Vector2D wide = {{"表", "x"}};
	CHECK(tablo::Settings{}.with_data(wide).to_string()
		  == "┌────┬───┐\n"
			 "│ 表 │ x │\n"
			 "└────┴───┘\n");
}
