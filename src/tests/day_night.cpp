/*
 * Modified 2026-12-28: test the landscape season calendar and wind animation.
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

TEST_CASE("Tree wind moves across tiles in five-tick steps")
{
	for (unsigned tick = 0; tick < 640; ++tick) {
		const auto frame = TreeWindFrame(tick, 7, 4, 1);
		CHECK(frame == TreeWindFrame(tick + 5, 8, 4, 1));
		CHECK(frame == TreeWindFrame(tick + 5, 7, 3, 1));
		CHECK(frame == TreeWindFrame(tick + 5, 7, 4, 0));
		CHECK(frame == TreeWindFrame(tick - tick % 5, 7, 4, 1));
	}
}

TEST_CASE("Tree gusts play complete sequences with variable calm periods")
{
	unsigned previous = 0;
	unsigned calm = 0;
	unsigned gusts = 0;
	unsigned shortest = 32;
	unsigned longest = 0;
	for (unsigned step = 0; step < 32 * 16; ++step) {
		const auto frame = TreeWindFrame(step * 5, 0, 0, 0);
		REQUIRE(frame < 12);
		if (previous == 0 && frame == 1) {
			if (gusts > 0) {
				CHECK(calm >= 6);
				shortest = std::min(shortest, calm);
				longest = std::max(longest, calm);
			}
			++gusts;
			calm = 0;
		} else if (frame == 0) {
			CHECK((previous == 0 || previous == 11));
			++calm;
		} else {
			CHECK(frame == previous + 1);
		}
		previous = frame;
	}
	CHECK(previous == 0);
	CHECK(gusts == 16);
	CHECK(shortest < longest);
}

TEST_CASE("Wind traverses the map edges and reaches each tree in turn")
{
	for (const unsigned edge : {0U, 4094U}) {
		unsigned staggered = 0;
		unsigned resumed = 0;
		for (unsigned step = 0; step < 96; ++step) {
			const auto tick = step * 5;
			const auto first = TreeWindFrame(tick, edge, 0, 0);
			CHECK(first == TreeWindFrame(tick + 5, edge + 1, 0, 0));
			CHECK(first == TreeWindFrame(tick, edge + 1, 1, 0));
			if (first == 1) {
				++resumed;
				for (unsigned tree = 1; tree < 4; ++tree) {
					CHECK(TreeWindFrame(tick, edge, 0, tree) == 1 + tree);
					++staggered;
				}
			}
		}
		CHECK(resumed >= 2);
		CHECK(staggered == resumed * 3);
	}
}
