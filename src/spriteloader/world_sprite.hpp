/*
 * This file is part of OpenTTD.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/** @file world_sprite.hpp Cache-time enlargement of missing world sprite zoom levels. */

#ifndef SPRITELOADER_WORLD_SPRITE_HPP
#define SPRITELOADER_WORLD_SPRITE_HPP

#include "spriteloader.hpp"
#include "../table/sprites.h"

/** Repeat the entire pixel, including transparency and company colour data.
 * Expand one row and copy it vertically instead of dividing per destination pixel. */
inline void ReplicateSpritePixels(const SpriteLoader::Sprite &src, SpriteLoader::Sprite &dst, size_t factor)
{
	assert(factor > 0 && dst.width == src.width * factor && dst.height == src.height * factor);
	if (src.width == 0 || src.height == 0) return;
	for (size_t y = 0; y < src.height; ++y) {
		const auto *from = src.data + y * src.width;
		auto *row = dst.data + y * factor * dst.width;
		for (size_t x = 0; x < src.width; ++x) std::fill_n(row + x * factor, factor, from[x]);
		for (size_t j = 1; j < factor; ++j) std::copy_n(row, dst.width, row + j * dst.width);
	}
}

/** Only known world ranges. The base set interleaves cursors and buttons with map tiles. */
constexpr bool IsWorldSpriteForEnlargement(SpriteID id, SpriteType type, ZoomLevel source_limit)
{
	if (type != SpriteType::Normal || source_limit != ZoomLevel::Min) return false;

	return (id >= SPR_FOUNDATION_BASE && id < SPR_IMG_RAIL_NS) ||
			(id >= SPR_ORIGINAL_SIGNALS_BASE && id < SPR_IMG_SIGNAL_ELECTRIC_NORM) ||
			(id >= SPR_TRACK_FENCE_FLAT_X && id < SPR_IMG_ROAD_Y_DIR) ||
			(id >= SPR_ROAD_PAVED_STRAIGHT_Y && id < SPR_CURSOR_TREE) ||
			(id > SPR_CURSOR_TREE && id < SPR_IMG_ROAD_TUNNEL) ||
			(id >= SPR_BTGEN_RAIL_X_SLOPE_DOWN && id < SPR_CURSOR_BRIDGE) ||
			(id >= SPR_TRANSMITTER && id < SPR_CURSOR_AIRPORT) ||
			(id >= SPR_DOCK_SLOPE_NE && id <= SPR_DOCK_FLAT_Y) ||
			(id > SPR_DOCK_FLAT_Y && id < SPR_DIESEL_SMOKE_0) || // Trains
			(id > SPR_FLAG_VEH_RUNNING && id < SPR_CURSOR_DOCK) || // Road vehicles
			(id > SPR_CURSOR_DOCK && id < SPR_CHIMNEY_SMOKE_0) || // Ships
			(id > SPR_BREAKDOWN_SMOKE_3 && id <= SPR_ROTOR_MOVING_3) || // Aircraft and rotors
			(id >= SPR_FLAT_BARE_LAND && id <= SPR_BUOY) ||
			(id >= SPR_HEDGE_BUSHES && id < SPR_CARGO_PASSENGERS) ||
			(id >= SPR_BTSGA_MONO_X_REAR && id <= SPR_BOUGHT_LAND) ||
			(id >= SPR_SIGNALS_BASE && id < SPR_CANALS_BASE && (id - SPR_SIGNALS_BASE) % 16 < 12) ||
			(id >= SPR_CANALS_BASE && id < SPR_IMG_BUILD_LOCK) ||
			(id >= SPR_AQUEDUCT_BASE && id < SPR_AUTORAIL_BASE) ||
			(id >= SPR_ELRAIL_BASE && id < SPR_BUILD_NS_ELRAIL) ||
			(id >= SPR_SHORE_BASE && id < SPR_AIRPORT_PREVIEW_BASE) ||
			(id >= SPR_ROADSTOP_BASE && id < SPR_TRAMWAY_BASE) ||
			(id >= SPR_TRAMWAY_OVERLAY && id < SPR_EMPTY_BOUNDING_BOX) ||
			(id >= SPR_ROAD_WAYPOINTS_BASE && id < SPR_NEWGRFS_BASE);
}

/** Preserve all RGB remap masks, both company ramps and animated water. */
constexpr bool IsFixedWorldColour(const SpriteLoader::CommonPixel &p, bool rgb)
{
	return p.a == 255 && (rgb ? p.m == 0 : p.m < PALETTE_ANIM_START &&
			!(p.m >= 0xC6 && p.m <= 0xCD) && !(p.m >= 0x50 && p.m <= 0x57));
}

/**
 * For a missing 2x level, choose the original pixel closest to the mean of a
 * complete 2x2 source block. Keep the legacy sample for ties and high contrast
 * strokes, so a one-pixel highlight cannot disappear into the background.
 */
inline SpriteLoader::CommonPixel SampleWorldSpriteBlock(const SpriteLoader::CommonPixel *src, size_t stride, bool rgb, const Palette &palette)
{
	const auto &original = src[src[1].a != 0 ? 1 : 0];
	const size_t offsets[] = {1, 0, stride, stride + 1};
	Colour colours[4];
	int r = 0, g = 0, b = 0;
	for (size_t i = 0; i < 4; ++i) {
		const auto &pixel = src[offsets[i]];
		if (!IsFixedWorldColour(pixel, rgb)) return original;
		const Colour colour = rgb ? Colour(pixel.r, pixel.g, pixel.b) : palette.palette[pixel.m];
		colours[i] = colour;
		r += colour.r;
		g += colour.g;
		b += colour.b;
	}

	auto distance = [=](Colour c) {
		const int dr = 4 * c.r - r;
		const int dg = 4 * c.g - g;
		const int db = 4 * c.b - b;
		return dr * dr + dg * dg + db * db;
	};
	size_t best = 0;
	for (size_t i = 1; i < 4; ++i) {
		if (distance(colours[i]) < distance(colours[best])) best = i;
	}
	/* Bound changes to less than a quarter of the range of each channel. */
	if (std::abs(colours[best].r - colours[0].r) >= 64 || std::abs(colours[best].g - colours[0].g) >= 64 ||
			std::abs(colours[best].b - colours[0].b) >= 64) return original;
	return src[offsets[best]];
}

/**
 * Refine diagonal stair steps in an already replicated 2x or 4x image.
 * An edge must continue through the neighbourhood. Square corners, isolated
 * pixels and ambiguous junctions keep their original nearest-neighbour blocks.
 * Copy whole pixels to keep the exact colour and never interpolate palette IDs.
 */
inline void RefineWorldSpriteEdges(const SpriteLoader::Sprite &src, SpriteLoader::Sprite &dst, int scale)
{
	using Pixel = SpriteLoader::CommonPixel;
	assert(scale == 2 || scale == 4);
	assert(dst.width == src.width * scale && dst.height == src.height * scale);

	auto equal = [](const Pixel &a, const Pixel &b) {
		return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a && a.m == b.m;
	};
	const bool rgb = src.colours.Test(SpriteComponent::RGB);

	for (int y = 1; y + 1 < src.height; ++y) {
		for (int x = 1; x + 1 < src.width; ++x) {
			const Pixel *p = src.data + static_cast<size_t>(y) * src.width + x;
			if (!IsFixedWorldColour(*p, rgb)) continue;

			/* Exactly one neighbour on each axis must match the centre. */
			const int dx = equal(*p, p[-1]) ? 1 : -1;
			const int dy = equal(*p, p[-src.width]) ? src.width : -src.width;
			const Pixel &other = p[dx];
			if (!IsFixedWorldColour(other, rgb) || equal(*p, other) || !equal(other, p[dy])) continue;
			if (!equal(*p, p[-dx]) || !equal(*p, p[-dy])) continue;
			if (!equal(*p, p[dx - dy]) && !equal(*p, p[dy - dx])) continue;

			const int ox = x * scale + (dx > 0 ? scale - 1 : 0);
			const int oy = y * scale + (dy > 0 ? scale - 1 : 0);
			Pixel *corner = dst.data + static_cast<size_t>(oy) * dst.width + ox;
			*corner = other;
			if (scale == 4) {
				corner[-dx] = other;
				corner[dy > 0 ? -dst.width : dst.width] = other;
			}
		}
	}
}

#endif /* SPRITELOADER_WORLD_SPRITE_HPP */
