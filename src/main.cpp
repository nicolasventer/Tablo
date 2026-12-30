#include <iostream>
#include <optional>
#include <string>

#include <tablo.hpp>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{

	void enable_utf8()
	{
#ifdef _WIN32
		SetConsoleOutputCP(CP_UTF8);
#endif
	}

} // namespace

int main()
{
	enable_utf8();

	tablo::Vector2D rows = {{"Part", "Qty", "Note"},
		{"bolt", "12", "M6"},
		{"washer", "24", "fits M6\nspare in bin 4"},
		{"hex nut", "12", "zinc"},
		{"steel bracket", "4", "wall mount"},
		{"cable tie", "50", "black"},
		{"dowel pin", "8", "6 mm"}};

	std::cout << tablo::Settings{}
					 .table_border(tablo::EBorderFlag::ALL)
					 .double_border(tablo::EDoubleBorderFlag::FIRST_ROW)
					 .with_data(rows)
					 .to_string()
			  << '\n';

	tablo::Vector1D values = {"1", "22", "333"};
	std::cout << tablo::with_data(values).to_string() << '\n';
	std::cout << tablo::with_data(values).direction(tablo::EDirection::COLUMN).to_string() << '\n';

	tablo::Vector2D plain = {{"aa", "b"}, {"c", "dddd"}};
	std::cout << tablo::to_string_with_data(plain);

	return 0;
}
