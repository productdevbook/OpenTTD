/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file day_night.cpp Check viewport light modes and cycle boundaries. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../day_night.h"
#include "../safeguards.h"

TEST_CASE("Landscape lighting: fixed modes and cycle transitions")
{
	CHECK(LandscapeDarkness(0, 2048) == 0);
	CHECK(LandscapeDarkness(2, 0) == 32);
	CHECK(LandscapeDarkness(3, 0) == 64);
	CHECK(LandscapeDarkness(1, 0) == 0);
	CHECK(LandscapeDarkness(1, 1024) == 32);
	CHECK(LandscapeDarkness(1, 2048) == 64);
	CHECK(LandscapeDarkness(1, 3072) == 32);

	for (unsigned tick = 0; tick < 4096; ++tick) {
		const auto darkness = LandscapeDarkness(1, tick);
		const auto next = LandscapeDarkness(1, tick + 1);
		REQUIRE(darkness == LandscapeDarkness(1, tick + 4096));
		REQUIRE(darkness <= 64);
		REQUIRE(std::max(darkness, next) - std::min(darkness, next) <= 1);
	}
}
