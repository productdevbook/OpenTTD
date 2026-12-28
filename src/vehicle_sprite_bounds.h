/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file vehicle_sprite_bounds.h Pixel bounds for vehicle sprites and their separate parts. */

#ifndef VEHICLE_SPRITE_BOUNDS_H
#define VEHICLE_SPRITE_BOUNDS_H

#include "core/geometry_type.hpp"
#include "zoom_func.h"

/** Match GfxBlitter, which rounds the origin and image dimensions independently. */
inline Rect VehicleLayerBounds(int x, int y, int width, int height, ZoomLevel zoom)
{
	int left = UnScaleByZoom(x, zoom);
	int top = UnScaleByZoom(y, zoom);
	return {left, top, left + UnScaleByZoom(width, zoom) - 1, top + UnScaleByZoom(height, zoom) - 1};
}

/** Combine inclusive rectangles. A single pixel at the origin is a valid layer. */
inline Rect JoinVehicleLayers(const Rect &a, const Rect &b)
{
	return {std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right), std::max(a.bottom, b.bottom)};
}

/** Keep the purchase icon centred between the two heads, including odd spacing. */
inline Rect MultiheadIconBounds(const Rect &front, const Rect &rear, int spacing)
{
	return JoinVehicleLayers(front.Translate(-spacing / 2, 0), rear.Translate(spacing - spacing / 2, 0));
}

#endif /* VEHICLE_SPRITE_BOUNDS_H */
