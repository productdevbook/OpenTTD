/*
 * This file is part of OpenTTD.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/** @file world_sprite.cpp Test enlargement of synthetic map tiles without loading artwork. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../spriteloader/world_sprite.hpp"
#include "../safeguards.h"

TEST_CASE("World enlargement excludes cursors, interface sprites and explicit resolution limits")
{
	for (SpriteID id : {SPR_RAIL_TRACK_BASE, SPR_ROAD_DEPOT, SPR_BUILD_TALLOFFICE_00, SPR_LIGHTHOUSE,
			SPR_FLAT_GRASS_TILE, SPR_FLAT_WATER_TILE, SPR_DOCK_FLAT_Y, SPR_TRUCK_STOP_NW_BUILD_C,
			SPR_TRAMWAY_OVERLAY, SPR_SHORE_BASE, SPR_BRIDGE_DECKS_BASE, SpriteID{1576}}) {
		CHECK(IsWorldSpriteForEnlargement(id, SpriteType::Normal, ZoomLevel::Min));
		CHECK_FALSE(IsWorldSpriteForEnlargement(id, SpriteType::Normal, ZoomLevel::In2x));
		CHECK_FALSE(IsWorldSpriteForEnlargement(id, SpriteType::Normal, ZoomLevel::Normal));
		CHECK_FALSE(IsWorldSpriteForEnlargement(id, SpriteType::Font, ZoomLevel::Min));
		CHECK_FALSE(IsWorldSpriteForEnlargement(id, SpriteType::MapGen, ZoomLevel::Min));
	}
	for (SpriteID id : {SPR_IMG_RAIL_NS, SPR_CURSOR_TREE, SPR_CURSOR_BRIDGE, SPR_IMG_BUILD_LOCK, SPR_IMG_BUY_LAND,
			SPR_IMG_SIGNAL_SEMAPHORE_NORM, SPR_CURSOR_NS_ELRAIL, SPR_IMG_TRAMWAY_X_DIR, SPR_CARGO_PASSENGERS,
			SPR_AIRPORT_PREVIEW_BASE, SPR_OPENTTD_BASE, SPR_NEWGRFS_BASE}) {
		CHECK_FALSE(IsWorldSpriteForEnlargement(id, SpriteType::Normal, ZoomLevel::Min));
	}
}

TEST_CASE("Vehicle sprite ranges stop at effects, cursors and vehicle status icons")
{
	for (SpriteID id = 2733; id <= 3905; ++id) {
		const bool vehicle = (id <= 3072) || (id >= 3092 && id <= 3667) ||
				(id >= 3669 && id <= 3700) || (id >= 3741 && id <= 3904);
		CHECK(IsWorldSpriteForEnlargement(id, SpriteType::Normal, ZoomLevel::Min) == vehicle);
	}
}

namespace {
using Pixel = SpriteLoader::CommonPixel;

/** Place one 3x3 neighbourhood in a replicated buffer and check every resulting pixel. */
void CheckWorldCorner(std::array<Pixel, 9> input, bool rgb, int dx, int dy, bool refine)
{
	const auto original = input;
	auto equal = [](const Pixel &a, const Pixel &b) {
		return std::tie(a.r, a.g, a.b, a.a, a.m) == std::tie(b.r, b.g, b.b, b.a, b.m);
	};
	for (int scale : {2, 4}) {
		std::array<Pixel, 144> pixels{};
		SpriteLoader::Sprite src{}, dst{};
		src.data = input.data();
		src.width = src.height = 3;
		src.colours.Set(rgb ? SpriteComponent::RGB : SpriteComponent::Palette);
		dst.data = pixels.data();
		dst.width = dst.height = 3 * scale;
		for (int y = 0; y < dst.height; ++y) {
			for (int x = 0; x < dst.width; ++x) pixels[y * dst.width + x] = input[y / scale * 3 + x / scale];
		}

		RefineWorldSpriteEdges(src, dst, scale);
		REQUIRE(std::equal(original.begin(), original.end(), input.begin(), equal));
		for (int y = 0; y < dst.height; ++y) {
			for (int x = 0; x < dst.width; ++x) {
				const int distance = std::abs(x - (dx > 0 ? 2 * scale - 1 : scale)) + std::abs(y - (dy > 0 ? 2 * scale - 1 : scale));
				const int index = y / scale * 3 + x / scale;
				const Pixel &expected = refine && index == 4 && distance < scale / 2 ? input[4 + dx] : input[index];
				REQUIRE(equal(pixels[y * dst.width + x], expected));
			}
		}
	}
}
} // namespace

TEST_CASE("World diagonals retain whole RGB and indexed colours in every orientation")
{
	for (bool rgb : {false, true}) {
		const Pixel centre = rgb ? Pixel{30, 80, 90, 255, 0} : Pixel{0, 0, 0, 255, 10};
		const Pixel edge = rgb ? Pixel{90, 90, 90, 255, 0} : Pixel{0, 0, 0, 255, 43};
		for (int dy : {-1, 1}) {
			for (int dx : {-1, 1}) {
				std::array<Pixel, 9> input;
				input.fill(centre);
				input[4 + dx] = input[4 + 3 * dy] = input[4 + dx + 3 * dy] = edge;
				CheckWorldCorner(input, rgb, dx, dy, true);
				input[4 + dx - 3 * dy] = input[4 - dx + 3 * dy] = edge;
				CheckWorldCorner(input, rgb, dx, dy, false); // Square corner.
			}
		}
	}
}

TEST_CASE("World enlargement preserves transparency, animated colours and masks")
{
	const Pixel centre{0, 0, 0, 255, 15};
	for (Pixel edge : {Pixel{}, Pixel{0, 0, 0, 128, 31}, Pixel{0, 0, 0, 255, 0xC6},
			Pixel{0, 0, 0, 255, 0x50}, Pixel{0, 0, 0, 255, PALETTE_ANIM_START}}) {
		CheckWorldCorner({edge, edge, centre, edge, centre, centre, centre, centre, centre}, false, -1, -1, false);
		CheckWorldCorner({centre, centre, edge, centre, edge, edge, edge, edge, edge}, false, -1, -1, false);
	}
	const Pixel rgb{15, 125, 40, 255, 0};
	const Pixel mask{70, 80, 60, 255, 5};
	CheckWorldCorner({mask, mask, rgb, mask, rgb, rgb, rgb, rgb, rgb}, true, -1, -1, false);
	CheckWorldCorner({rgb, rgb, rgb, rgb, mask, rgb, rgb, rgb, rgb}, true, -1, -1, false);
}

TEST_CASE("Missing 2x world levels use the closest original shade within the contrast limit")
{
	Palette palette{};
	auto grey = [](uint8_t shade) -> Pixel { return {shade, shade, shade, 255, 0}; };
	/* The padding column is not part of this block. */
	std::array<Pixel, 6> rgb{grey(20), grey(65), Pixel{}, grey(40), grey(55), Pixel{}};
	CHECK(SampleWorldSpriteBlock(rgb.data(), 3, true, palette).r == 40);
	rgb[1] = grey(245);
	CHECK(SampleWorldSpriteBlock(rgb.data(), 3, true, palette).r == 245);
	rgb[1] = grey(65);
	rgb[4].a = 128;
	CHECK(SampleWorldSpriteBlock(rgb.data(), 3, true, palette).r == 65);
	rgb[4] = grey(55);
	rgb[4].m = 7;
	CHECK(SampleWorldSpriteBlock(rgb.data(), 3, true, palette).r == 65);
	rgb[1].a = 0;
	CHECK(SampleWorldSpriteBlock(rgb.data(), 3, true, palette).r == 20);

	palette.palette[88] = Colour(60, 75, 12);
	palette.palette[25] = Colour(80, 95, 14);
	const Pixel grass{0, 0, 0, 255, 88};
	const Pixel leaf{0, 0, 0, 255, 25};
	std::array<Pixel, 4> indexed{grass, leaf, grass, grass};
	CHECK(SampleWorldSpriteBlock(indexed.data(), 2, false, palette).m == 88);
	indexed[3] = leaf;
	CHECK(SampleWorldSpriteBlock(indexed.data(), 2, false, palette).m == 25);
	indexed[1].m = PALETTE_ANIM_START;
	CHECK(SampleWorldSpriteBlock(indexed.data(), 2, false, palette).m == PALETTE_ANIM_START);
}

TEST_CASE("Exact enlargement repeats all five channels including transparent and remapped pixels")
{
	std::array<SpriteLoader::CommonPixel, 6> input{{
		{1, 2, 3, 0, 0}, {2, 3, 4, 127, 5}, {99, 23, 55, 255, 0},
		{0, 0, 0, 255, 198}, {0, 0, 0, 255, PALETTE_ANIM_START}, {50, 40, 30, 20, 10},
	}};
	for (size_t factor : {1U, 2U, 4U, 8U, 16U, 32U}) {
		SpriteLoader::Sprite src{}, dst{};
		src.data = input.data();
		src.width = 3;
		src.height = 2;
		dst.width = src.width * factor;
		dst.height = src.height * factor;
		std::vector<SpriteLoader::CommonPixel> output(dst.width * dst.height);
		dst.data = output.data();
		ReplicateSpritePixels(src, dst, factor);
		for (size_t i = 0; i < output.size(); ++i) {
			const auto &a = input[(i / dst.width / factor) * src.width + i % dst.width / factor];
			const auto &b = output[i];
			CHECK(std::tie(a.r, a.g, a.b, a.a, a.m) == std::tie(b.r, b.g, b.b, b.a, b.m));
		}
	}
}
