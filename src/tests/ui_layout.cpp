/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file ui_layout.cpp Layout tests for scaled interface controls. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../ui_layout.h"
#include "../safeguards.h"

TEST_CASE("UI: toolbar pages keep every command reachable")
{
	for (unsigned int size : {22U, 27U, 44U, 66U, 88U}) {
		for (unsigned int slots = 13; slots <= 32; ++slots) {
			const auto width = (slots + 1) * size - 1;
			std::array<bool, MainToolbarLayout::commands> seen{};
			for (bool lower : {false, true}) {
				const MainToolbarLayout row(width, size, lower);
				CHECK(row.count == std::clamp(slots, 16U, 30U));
				CHECK((row.buttons[row.count - 1] == WID_TN_SWITCH_BAR) == (slots < 30));
				for (unsigned int i = 0; i < row.count; ++i) {
					const auto id = row.buttons[i];
					if (i > 0) CHECK(id > row.buttons[i - 1]);
					if (id != WID_TN_SWITCH_BAR) seen.at(id) = true;
				}
			}
			CHECK(std::all_of(seen.begin(), seen.end(), [](bool found) { return found; }));
		}
	}
}

TEST_CASE("UI: tooltip stays within the usable screen")
{
	CHECK(GetTooltipTop(40, 800, 200, 220, 10, 80) == 230);
	CHECK(GetTooltipTop(40, 800, 750, 770, 10, 80) == 660);
	CHECK(GetTooltipTop(40, 800, 200, 220, 10, 700) == 40);
	CHECK(GetTooltipTop(40, 800, 200, 220, 10, 850) == 40);
}
