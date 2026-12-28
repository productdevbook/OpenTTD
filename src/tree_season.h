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

/** Spread budding and leaf loss across four weeks of each transition month. */
constexpr unsigned TreeSeason(unsigned mode, unsigned month, unsigned day, unsigned group)
{
	if (mode >= 1 && mode <= 4) return mode - 1;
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
	if (phase < start || phase >= start + 11) return 0;
	return phase - start + 1;
}

#endif /* TREE_SEASON_H */
