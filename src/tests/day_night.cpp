/*
 * Modified 2026-12-28: test the landscape season calendar.
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file day_night.cpp Check viewport light modes and cycle boundaries. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../day_night.h"
#include "../tree_season.h"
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

TEST_CASE("Trees change season in four weekly groups")
{
	for (unsigned season = 0; season < 4; ++season) {
		const unsigned month = 2 + season * 3;
		for (unsigned group = 0; group < 4; ++group) {
			const auto day = 1 + 7 * group;
			CHECK(TreeSeason(0, month, day, group) == season);
			if (group > 0) CHECK(TreeSeason(0, month, day - 1, group) == (season + 3) % 4);
			CHECK(TreeSeason(0, (month + 1) % 12, 1, group) == season);
			CHECK(TreeSeason(0, (month + 2) % 12, 28, group) == season);
			CHECK(TreeSeason(season + 1, 0, 1, group) == season);
		}
	}
}

TEST_CASE("A gust travels one tile per frame and loops after sixty ticks")
{
	for (unsigned tick = 0; tick < 60; ++tick) {
		CHECK(TreeWindFrame(tick, 7, 4, 1) < 12);
		CHECK(TreeWindFrame(tick, 7, 4, 1) == TreeWindFrame(tick + 5, 8, 4, 1));
		CHECK(TreeWindFrame(tick, 7, 4, 1) == TreeWindFrame(tick + 60, 7, 4, 1));
	}
}
