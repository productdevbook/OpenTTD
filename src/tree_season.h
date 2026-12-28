/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file tree_season.h Koru seasonal sprite selection. */
#ifndef TREE_SEASON_H
#define TREE_SEASON_H

#include <cstdint>
#include "zoom_type.h"

/** Koru's original tree replacements are grouped by variant, then growth stage.
 * MKT2 stores a separate seasonal bank. MKT3 appends mature wind frames. */
constexpr unsigned KORU_VARIANTS = 19;
constexpr unsigned KORU_STAGES = 7;
constexpr unsigned KORU_LIVING_STAGES = KORU_STAGES - 1;
constexpr unsigned KORU_MATURE_STAGE = 3;
constexpr unsigned KORU_SEASONS = 4;
constexpr unsigned KORU_WIND_FRAMES = 12;
constexpr unsigned KORU_BASE_COUNT = KORU_VARIANTS * KORU_STAGES;
constexpr unsigned KORU_MKT2_COUNT = KORU_SEASONS * KORU_LIVING_STAGES * KORU_VARIANTS;
constexpr unsigned KORU_MKT3_COUNT = KORU_MKT2_COUNT + KORU_SEASONS * KORU_WIND_FRAMES * KORU_VARIANTS;
constexpr unsigned KORU_INVALID_OFFSET = KORU_MKT3_COUNT;

/** Only animate mature trees at normal zoom or closer. */
inline constexpr bool TreeWindEnabled(bool pack, bool full_animation, ZoomLevel zoom)
{
	return pack && full_animation && zoom <= ZoomLevel::Normal;
}

/** Convert a replacement sprite offset to an Action 1 offset in season, stage, variant order. */
constexpr unsigned TreeSeasonOffset(unsigned season, unsigned offset)
{
	const unsigned stage = offset % KORU_STAGES;
	if (season >= KORU_SEASONS || offset >= KORU_BASE_COUNT || stage >= KORU_LIVING_STAGES) return KORU_INVALID_OFFSET;
	return (season * KORU_LIVING_STAGES + stage) * KORU_VARIANTS + offset / KORU_STAGES;
}

/** Wind sprites follow the seasonal bank in season, frame, variant order. */
constexpr unsigned TreeWindOffset(unsigned season, unsigned frame, unsigned offset)
{
	if (season >= KORU_SEASONS || frame >= KORU_WIND_FRAMES) return KORU_INVALID_OFFSET;
	if (offset >= KORU_BASE_COUNT || offset % KORU_STAGES != KORU_MATURE_STAGE) return KORU_INVALID_OFFSET;
	return KORU_MKT2_COUNT + (season * KORU_WIND_FRAMES + frame) * KORU_VARIANTS + offset / KORU_STAGES;
}

/** Spread budding and leaf loss across four weeks of each transition month. */
constexpr unsigned TreeSeason(unsigned mode, unsigned month, unsigned day, unsigned group)
{
	if (mode >= 1 && mode <= KORU_SEASONS) return mode - 1;
	const unsigned shifted = (month + 10) % 12;
	const unsigned season = shifted / 3;
	if (shifted % 3 == 0 && day <= 7 * (group % 4)) return (season + 3) % 4;
	return season;
}

/**
 * A gust travels one tile along either map axis per five-tick step. Each tree on
 * a tile samples the same wave with a small phase offset. Unsigned wrap
 * also gives tiles ahead of the origin a valid phase at tick zero.
 */
constexpr unsigned TreeWindFrame(uint64_t tick, unsigned x, unsigned y, unsigned tree)
{
	const uint64_t step = tick / 5 + y + tree - x;

	/* Stagger the start within each 32-step window without consuming game RNG.
	 * Eleven moving frames leave at least six calm steps between gusts. */
	uint32_t window = static_cast<uint32_t>(step >> 5);
	window ^= window >> 16;
	window *= 0x7feb352dU;
	window ^= window >> 15;
	const unsigned start = 1 + (window & 15);
	const unsigned phase = step & 31;
	if (phase < start || phase >= start + KORU_WIND_FRAMES - 1) return 0;
	return phase - start + 1;
}

#endif /* TREE_SEASON_H */
