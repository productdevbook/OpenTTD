/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file day_night.h Client-side landscape lighting. */
#ifndef DAY_NIGHT_H
#define DAY_NIGHT_H

#include <cstdint>

/**
 * Quantise the transitions so that a full redraw is only needed when the light changes.
 * At normal speed 4096 ticks take about two minutes. Start at noon.
 */
constexpr unsigned LandscapeDarkness(uint8_t mode, uint64_t ticks)
{
	if (mode == 3) return 64;
	if (mode == 2) return 32;
	if (mode != 1) return 0;

	const unsigned phase = ticks % 4096;
	const unsigned distance = phase > 2048 ? 4096 - phase : phase;
	if (distance <= 512) return 0;
	if (distance >= 1536) return 64;
	return (distance - 512) / 16;
}

#endif /* DAY_NIGHT_H */
