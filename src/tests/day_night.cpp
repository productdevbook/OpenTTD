/*
 * Modified 2026-12-28: test the landscape season calendar and wind animation.
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file day_night.cpp Check viewport light modes and cycle boundaries. */

#include "../stdafx.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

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

TEST_CASE("Landscape lighting: a complete cycle across the tick counter rollover")
{
	constexpr uint64_t last = std::numeric_limits<uint64_t>::max();
	constexpr uint64_t midnight = last - 2047;
	for (unsigned elapsed = 0; elapsed <= 4096; ++elapsed) {
		const uint64_t tick = midnight + elapsed;
		CHECK(LandscapeDarkness(1, tick) == LandscapeDarkness(1, 2048 + elapsed));
	}
	CHECK(LandscapeDarkness(1, last) == LandscapeDarkness(1, 0));
}

TEST_CASE("Landscape lighting: daylight and night plateaus extend across their midpoints")
{
	for (unsigned delta = 0; delta <= 512; ++delta) {
		CHECK(LandscapeDarkness(1, 4096 - delta) == 0);
		CHECK(LandscapeDarkness(1, 4096 + delta) == 0);
		CHECK(LandscapeDarkness(1, 2048 - delta) == 64);
		CHECK(LandscapeDarkness(1, 2048 + delta) == 64);
	}
	CHECK(LandscapeDarkness(1, 528) == 1);
	CHECK(LandscapeDarkness(1, 1535) == 63);
	CHECK(LandscapeDarkness(1, 2561) == 63);
	CHECK(LandscapeDarkness(1, 3568) == 1);
}

TEST_CASE("Landscape lighting: unknown settings use daylight and paused redraws keep their phase")
{
	for (unsigned mode = 4; mode <= 255; ++mode) {
		CHECK(LandscapeDarkness(static_cast<uint8_t>(mode), 2048) == 0);
	}

	/* A paused viewport may redraw repeatedly with no simulation ticks between draws. */
	constexpr uint64_t paused_tick = 1039;
	for (unsigned redraw = 0; redraw < 64; ++redraw) {
		CHECK(LandscapeDarkness(1, paused_tick) == 32);
	}
	CHECK(LandscapeDarkness(1, paused_tick + 1) == 33);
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

TEST_CASE("Koru MKT2 and MKT3 cover each Action 1 sprite exactly once")
{
	static_assert(KORU_BASE_COUNT == 133);
	static_assert(KORU_MKT2_COUNT == 456);
	static_assert(KORU_MKT3_COUNT == 1368);
	std::array<bool, KORU_MKT3_COUNT> visited{};
	unsigned next = 0;
	for (unsigned season = 0; season < KORU_SEASONS; ++season) {
		for (unsigned stage = 0; stage < KORU_LIVING_STAGES; ++stage) {
			for (unsigned variant = 0; variant < KORU_VARIANTS; ++variant) {
				const unsigned index = TreeSeasonOffset(season, variant * KORU_STAGES + stage);
				REQUIRE(index < KORU_MKT2_COUNT);
				CHECK(index == next);
				CHECK(!visited[index]);
				visited[index] = true;
				++next;
			}
		}
	}
	CHECK(next == KORU_MKT2_COUNT);
	for (unsigned season = 0; season < KORU_SEASONS; ++season) {
		for (unsigned frame = 0; frame < KORU_WIND_FRAMES; ++frame) {
			for (unsigned variant = 0; variant < KORU_VARIANTS; ++variant) {
				const unsigned index = TreeWindOffset(season, frame, variant * KORU_STAGES + KORU_MATURE_STAGE);
				REQUIRE(index >= KORU_MKT2_COUNT);
				REQUIRE(index < KORU_MKT3_COUNT);
				CHECK(index == next);
				CHECK(!visited[index]);
				visited[index] = true;
				++next;
			}
		}
	}
	CHECK(next == KORU_MKT3_COUNT);
	for (bool used : visited) CHECK(used);
}

TEST_CASE("Koru rejects invalid seasons, frames, variants and growth stages")
{
	for (unsigned offset = 0; offset < KORU_BASE_COUNT; ++offset) {
		if (offset % KORU_STAGES == 6) CHECK(TreeSeasonOffset(0, offset) == KORU_INVALID_OFFSET);
		if (offset % KORU_STAGES != 3) CHECK(TreeWindOffset(0, 0, offset) == KORU_INVALID_OFFSET);
	}
	for (unsigned invalid : {KORU_BASE_COUNT, KORU_BASE_COUNT + KORU_MATURE_STAGE, ~0U}) {
		CHECK(TreeSeasonOffset(0, invalid) == KORU_INVALID_OFFSET);
		CHECK(TreeWindOffset(0, 0, invalid) == KORU_INVALID_OFFSET);
	}
	CHECK(TreeSeasonOffset(KORU_SEASONS, 0) == KORU_INVALID_OFFSET);
	CHECK(TreeWindOffset(KORU_SEASONS, 0, KORU_MATURE_STAGE) == KORU_INVALID_OFFSET);
	CHECK(TreeWindOffset(0, KORU_WIND_FRAMES, KORU_MATURE_STAGE) == KORU_INVALID_OFFSET);
}

TEST_CASE("Tree wind requires the pack, full animation and normal zoom or closer")
{
	for (bool pack : {false, true}) {
		for (bool animation : {false, true}) {
			const bool enabled = pack && animation;
			for (ZoomLevel zoom : {ZoomLevel::In4x, ZoomLevel::In2x, ZoomLevel::Normal}) {
				CHECK(TreeWindEnabled(pack, animation, zoom) == enabled);
			}
			for (ZoomLevel zoom : {ZoomLevel::Out2x, ZoomLevel::Out4x, ZoomLevel::Out8x}) {
				CHECK(!TreeWindEnabled(pack, animation, zoom));
			}
		}
	}
}
