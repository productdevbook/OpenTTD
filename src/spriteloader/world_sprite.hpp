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

/**
 * Follow a narrow stroke or a boundary between two solid surfaces. A stroke
 * must stand out from both sides of the stroke. Reject crossings, ambiguous
 * branches, isolated dots and any pixels used for transparency or animation.
 * Move each end of the output strip by equal amounts to retain its thickness.
 */
inline void RefineSpriteStrokes(const SpriteLoader::Sprite &src, SpriteLoader::Sprite &dst, int scale, const Palette &palette)
{
	using Pixel = SpriteLoader::CommonPixel;
	assert(scale == 2 || scale == 4);
	assert(dst.width == src.width * scale && dst.height == src.height * scale);
	const bool rgb = src.colours.Test(SpriteComponent::RGB);
	auto light = [&](const Pixel &p) {
		const Colour c = rgb ? Colour(p.r, p.g, p.b) : palette.palette[p.m];
		return (2 * c.r + 5 * c.g + c.b) / 8;
	};

	auto mix = [rgb](const Pixel &a, const Pixel &b, int weight) {
		if (!rgb || weight == 4) return weight >= 2 ? b : a;
		auto blend = [weight](int u, int v) { return static_cast<uint8_t>((u * (4 - weight) + v * weight + 2) / 4); };
		return Pixel{blend(a.r, b.r), blend(a.g, b.g), blend(a.b, b.b), 255, 0};
	};
	auto matches = [rgb](const Pixel &a, const Pixel &b) {
		if (!IsFixedWorldColour(b, rgb)) return false;
		if (!rgb) return a.m == b.m;
		return std::abs(a.r - b.r) <= 24 && std::abs(a.g - b.g) <= 24 && std::abs(a.b - b.b) <= 24;
	};
	auto displacement = [scale](int i, int previous, int next) {
		return previous * (2 * scale - 2 * i - 1) + next * (2 * i + 1);
	};

	for (int axis = 0; axis < 2; ++axis) {
		const int along = axis == 0 ? 1 : src.width;
		const int across = axis == 0 ? src.width : 1;
		const int step = axis == 0 ? 1 : dst.width;
		const int normal = axis == 0 ? dst.width : 1;
		const int margin_x = axis == 0 ? 1 : 2;
		const int margin_y = axis == 0 ? 2 : 1;
		for (int y = margin_y; y + margin_y < src.height; ++y) {
			for (int x = margin_x; x + margin_x < src.width; ++x) {
				const Pixel *p = src.data + static_cast<size_t>(y) * src.width + x;
				if (!IsFixedWorldColour(*p, rgb)) continue;
				const int centre = light(*p);
				const int sign = centre >= 128 ? 1 : -1;
				auto isolated = [&](const Pixel *q) {
					for (int side : {-across, across}) {
						if (!IsFixedWorldColour(q[side], rgb) || sign * (centre - light(q[side])) < 64) return false;
					}
					return true;
				};
				Pixel *block = dst.data + static_cast<size_t>(y * scale) * dst.width + x * scale;
				if (!isolated(p)) {
					/* A surface boundary needs two samples of each colour in
					 * all three columns. This avoids smoothing texture and text. */
					if ((axis == 0 ? y + 3 >= src.height : x + 3 >= src.width)) continue;
					const Pixel &other = p[across];
					if (!IsFixedWorldColour(other, rgb) || std::abs(centre - light(other)) < 56) continue;
					if (!matches(*p, p[-across]) || !matches(other, p[2 * across])) continue;
					auto boundary = [&](int direction) {
						for (int offset = -1; offset <= 1; ++offset) {
							const Pixel *q = p + direction + offset * across;
							if (matches(*p, *q) && matches(other, q[across]) &&
									matches(*p, q[-across]) && matches(other, q[2 * across])) return offset;
						}
						return 2;
					};
					const int before = boundary(-along);
					if (before == 2) continue;
					const int after = boundary(along);
					if (after == 2 || before == after || (axis == 1 && before && after)) continue;
					for (int i = 0; i < scale; ++i) {
						const int shift = displacement(i, before, after);
						for (int j = -scale / 2; j < scale / 2; ++j) {
							const int coverage = std::clamp(shift - 4 * j, 0, 4);
							block[i * step + (scale + j) * normal] = mix(other, *p, coverage);
						}
					}
					continue;
				}

				auto trace = [&](int direction) {
					int found = 2;
					for (int offset = -1; offset <= 1; ++offset) {
						const Pixel *q = p + direction + offset * across;
						if (!matches(*p, *q)) continue;
						if (found != 2 || !isolated(q)) return 2;
						found = offset;
					}
					return found;
				};
				const int previous = trace(-along);
				if (previous == 2) continue;
				const int next = trace(along);
				if (next == 2 || previous == next) continue;
				/* A 45-degree stroke can be detected from both directions. */
				if (axis == 1 && previous != 0 && next != 0) continue;

				for (int i = 0; i < scale; ++i) {
					/* Interpolate the centre line between adjacent column midpoints
					 * in quarter pixels, sampled at the output pixel centres. */
					const int shift = displacement(i, previous, next);
					const int side = shift > 0 ? 1 : -1;
					const Pixel &background = p[-side * across];
					Pixel *edge = block + i * step + (side > 0 ? 0 : (scale - 1) * normal);
					for (int j = 0; 4 * j < std::abs(shift); ++j) {
						const int weight = std::min(4, std::abs(shift) - 4 * j);
						Pixel &trailing = edge[j * side * normal];
						Pixel &leading = edge[(scale + j) * side * normal];
						if (!IsFixedWorldColour(trailing, rgb) || !IsFixedWorldColour(leading, rgb)) continue;
						trailing = mix(*p, background, weight);
						leading = mix(p[side * across], *p, weight);
					}
				}
			}
		}
	}
}

/**
 * Work between source pixel centres. Each 2x2 neighbourhood owns a disjoint
 * square in the output, so the result does not depend on traversal order.
 * Never mix palette indices, company colours or partial alpha.
 */
inline void RefineSpriteContours(const SpriteLoader::Sprite &src, SpriteLoader::Sprite &dst, int scale)
{
	using Pixel = SpriteLoader::CommonPixel;
	assert(scale == 2 || scale == 4);
	assert(dst.width == src.width * scale && dst.height == src.height * scale);
	if (!src.colours.Test(SpriteComponent::RGB)) return;

	auto distance = [](const Pixel &a, const Pixel &b) {
		return std::max({std::abs(a.r - b.r), std::abs(a.g - b.g), std::abs(a.b - b.b)});
	};
	auto luma = [](const Pixel &p) { return (2 * p.r + 5 * p.g + p.b) / 8; };
	const int unit = 2 * scale;
	const int area = unit * unit;

	for (int y = 0; y + 1 < src.height; ++y) {
		for (int x = 0; x + 1 < src.width; ++x) {
			const Pixel *p = src.data + static_cast<size_t>(y) * src.width + x;
			const Pixel q[] = {p[0], p[1], p[src.width], p[src.width + 1]};
			if (!std::ranges::all_of(q, [](const Pixel &v) { return IsFixedWorldColour(v, true); })) continue;

			const int spread = std::max({distance(q[0], q[1]), distance(q[0], q[2]), distance(q[0], q[3])});
			if (spread == 0) continue;
			/* Keep straight horizontal and vertical boundaries sharp. */
			if ((distance(q[0], q[1]) == 0 && distance(q[2], q[3]) == 0) ||
					(distance(q[0], q[2]) == 0 && distance(q[1], q[3]) == 0)) continue;
			const bool texture = spread <= 36 && distance(q[1], q[2]) <= 36 &&
					distance(q[1], q[3]) <= 36 && distance(q[2], q[3]) <= 36;
			int corner = -1;
			bool diagonal = false;
			if (!texture) {
				if (x == 0 || y == 0 || x + 2 >= src.width || y + 2 >= src.height) continue;
				/* Look for a lone corner continuing diagonally, or two
				 * diagonal points surrounded by a contrasting background. */
				for (int k = 0; k < 4; ++k) {
					const int contrast = luma(q[k]) - luma(q[k ^ 1]);
					if (std::abs(contrast) < 70 || distance(q[k ^ 1], q[k ^ 2]) > 40) continue;
					const bool pair = distance(q[k], q[k ^ 3]) <= 24;
					if (!pair && distance(q[k ^ 1], q[k ^ 3]) > 40) continue;
					const int dx = (k & 1) ? 1 : -1;
					const int dy = (k & 2) ? src.width : -src.width;
					const Pixel *base = p + (k & 1) + (k >> 1) * src.width;
					auto same = [&](int offset) {
						return IsFixedWorldColour(base[offset], true) && distance(q[k], base[offset]) <= 28;
					};
					if (same(dx) && same(dy)) continue;
					if (!same(dx - dy) && !same(dy - dx) && !same(dx + dy)) continue;
					if (pair && !same(dx + dy) && !same(dx) && !same(dy)) continue;
					/* Two competing diagonals are a texture, not a contour. */
					if (pair && corner >= 0 && (corner ^ k) != 3) {
						corner = -1;
						break;
					}
					corner = k;
					diagonal = pair;
					if (!pair) break;
				}
				if (corner < 0) continue;
			}

			/* The stroke fitter already handles long edges. Never process
			 * a footprint twice, even if only its outside pixel changed. */
			Pixel *start = dst.data + static_cast<size_t>(y * scale + scale / 2) * dst.width + x * scale + scale / 2;
			bool claimed = false;
			for (int j = 0; !claimed && j < scale; ++j) {
				for (int i = 0; i < scale; ++i) {
					const auto &original = q[(j >= scale / 2 ? 2 : 0) + (i >= scale / 2)];
					if (distance(start[j * dst.width + i], original) != 0) {
						claimed = true;
						break;
					}
				}
			}
			if (claimed) continue;
			for (int j = 0; j < scale; ++j) {
				auto *row = start + j * dst.width;
				for (int i = 0; i < scale; ++i) {
					const int u = 2 * i + 1, v = 2 * j + 1;
					Pixel &out = row[i];
					if (texture) {
						/* Limit smoothing to half the local bilinear correction. */
						auto sample = [&](uint8_t Pixel::*channel) {
							int top = (unit - u) * (q[0].*channel) + u * (q[1].*channel);
							int bottom = (unit - u) * (q[2].*channel) + u * (q[3].*channel);
							return static_cast<uint8_t>(((unit - v) * top + v * bottom + area * (out.*channel) + area) / (2 * area));
						};
						out = {sample(&Pixel::r), sample(&Pixel::g), sample(&Pixel::b), 255, 0};
					} else {
						int a = (corner & 1) ? unit - u : u;
						int b = (corner & 2) ? unit - v : v;
						int coverage = diagonal ? 3 * area / 2 - 2 * unit * std::abs(a - b) :
								3 * (unit - a) * (unit - b) - 3 * area / 4;
						coverage = std::clamp(coverage, 0, area);
						const Pixel &line = q[corner];
						const Pixel &ground = q[corner ^ (a > b ? 1 : 2)];
						auto mix = [&](int c, int g) { return static_cast<uint8_t>((coverage * c + (area - coverage) * g + area / 2) / area); };
						out = {mix(line.r, ground.r), mix(line.g, ground.g), mix(line.b, ground.b), 255, 0};
					}
				}
			}
		}
	}
}

#endif /* SPRITELOADER_WORLD_SPRITE_HPP */
