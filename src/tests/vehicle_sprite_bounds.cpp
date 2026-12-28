/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file vehicle_sprite_bounds.cpp Regression tests for vehicle icon placement. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"
#include "../vehicle_sprite_bounds.h"

#include "../safeguards.h"

TEST_CASE("Vehicle sprite bounds match blitter rounding at each GUI zoom")
{
	for (ZoomLevel zoom : {ZoomLevel::Normal, ZoomLevel::In2x, ZoomLevel::In4x}) {
		int scale = ScaleByZoom(1, zoom);
		for (int x = -7; x <= 7; ++x) {
			for (int width = 1; width <= 17; ++width) {
				Rect layer = VehicleLayerBounds(x, -x, width, width + 1, zoom);
				CHECK(layer.left == (x > 0 ? (x + scale - 1) / scale : x / scale));
				CHECK(layer.top == (x < 0 ? (-x + scale - 1) / scale : -x / scale));
				CHECK(layer.Width() == (width + scale - 1) / scale);
				CHECK(layer.Height() == (width + scale) / scale);
			}
		}
	}
}

TEST_CASE("Vehicle sprite layers retain single pixels and separate rotor extents")
{
	/* Rounding the merged 15-pixel span would lose the last column. */
	const Rect left = VehicleLayerBounds(-9, -1, 1, 3, ZoomLevel::Normal);
	const Rect right = VehicleLayerBounds(1, -3, 5, 5, ZoomLevel::Normal);
	const Rect stack = JoinVehicleLayers(left, right);
	CHECK(stack.left == -2);
	CHECK(stack.right == 2);
	CHECK(stack.Width() == 5);
	CHECK(stack.Translate(64 - stack.right, 0).right == 64);

	const Rect origin = VehicleLayerBounds(0, 0, 1, 1, ZoomLevel::Normal);
	const Rect light = VehicleLayerBounds(5, 6, 3, 5, ZoomLevel::Normal);
	const Rect both = JoinVehicleLayers(origin, light);
	CHECK(both.left == 0);
	CHECK(both.top == 0);
	CHECK(both.right == 2);
	CHECK(both.bottom == 3);

	const Rect cabin{-6, -4, 8, 2};
	const Rect rotor{-12, -3, 10, 3};
	const Rect helicopter = JoinVehicleLayers(cabin, rotor.Translate(0, -5));
	CHECK(helicopter.left == -12);
	CHECK(helicopter.right == 10);
	CHECK(helicopter.top == -8);
	CHECK(helicopter.bottom == 2);
}

TEST_CASE("Multihead train icons include both heads with odd spacing and vertical offsets")
{
	const Rect front{-12, -9, 11, 0};
	const Rect rear{-11, -4, 14, 4};
	const Rect icon = MultiheadIconBounds(front, rear, 31);
	CHECK(icon.left == -27);
	CHECK(icon.right == 30);
	CHECK(icon.Width() == 58);
	CHECK(icon.top == -9);
	CHECK(icon.Height() == 14);

	const Rect wide = MultiheadIconBounds({-16, -9, 40, 4}, {-38, -7, 11, 0}, 16);
	CHECK(wide.left == -30);
	CHECK(wide.right == 32);
}
