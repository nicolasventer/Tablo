#include <iostream>
#include <string>

#include <tablo.hpp>

int main()
{
	const tablo::VectorData header = {"Item", "Qty", "Ready", "Note"};
	const tablo::VectorData washer = {"washer", 24, true, std::string("zinc")};

	int qty = 12;
	bool ready = false;
	std::string note = "bin 4";

	tablo::Settings settings;
	settings.set_table_border(tablo::EBorderFlag::ALL)
		.set_special_cells(tablo::ESpecialCellsFlag::FIRST_ROW)
		.add_data(header)
		.add_data(washer)
		.add_data([&]() -> tablo::VectorData { return {"bolt", qty, ready, note}; });

	std::cout << settings.to_string() << '\n';

	qty = 24;
	ready = true;
	note = "restocked";

	std::cout << settings.to_string() << '\n';

	const tablo::VectorData values = {1, 22, 333};
	std::cout << tablo::add_data(values).to_string() << '\n';
	std::cout << tablo::add_data(values).set_direction(tablo::EDirection::COLUMN).to_string() << '\n';

	tablo::Settings piped;
	piped | header | washer | [&]() -> tablo::VectorData { return {"bolt", qty, ready, note}; };
	piped | tablo::ESpecialCellsFlag::FIRST_ROW;
	std::cout << (piped | tablo::render());

	return 0;
}
