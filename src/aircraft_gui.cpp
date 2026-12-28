/*
 * Modified 2026-12-28: align vehicle icon measurements with the sprite blitter.
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file aircraft_gui.cpp The GUI of aircraft. */

#include "stdafx.h"
#include "vehicle_sprite_bounds.h"
#include "aircraft.h"
#include "vehicle_gui.h"
#include "newgrf_engine.h"
#include "strings_func.h"
#include "vehicle_func.h"
#include "window_gui.h"
#include "zoom_func.h"

#include "table/strings.h"

#include "safeguards.h"

/**
 * Draw the details for the given vehicle at the given position
 *
 * @param v     current vehicle
 * @param r     the Rect to draw within
 */
void DrawAircraftDetails(const Aircraft *v, const Rect &r)
{
	Money feeder_share = 0;

	int y = r.top;
	for (const Aircraft *u = v; u != nullptr; u = u->Next()) {
		if (u->IsNormalAircraft()) {
			DrawString(r.left, r.right, y, GetString(STR_VEHICLE_INFO_BUILT_VALUE, PackEngineNameDParam(u->engine_type, EngineNameContext::VehicleDetails), u->build_year, u->value));
			y += GetCharacterHeight(FontSize::Normal);

			if (u->Next()->cargo_cap != 0) {
				DrawString(r.left, r.right, y, GetString(STR_VEHICLE_INFO_CAPACITY_CAPACITY, u->cargo_type, u->cargo_cap, u->Next()->cargo_type, u->Next()->cargo_cap, GetCargoSubtypeText(u)));
			} else {
				DrawString(r.left, r.right, y, GetString(STR_VEHICLE_INFO_CAPACITY, u->cargo_type, u->cargo_cap, GetCargoSubtypeText(u)));
			}
			y += GetCharacterHeight(FontSize::Normal) + WidgetDimensions::scaled.vsep_normal;
		}

		if (u->cargo_cap != 0) {
			uint cargo_count = u->cargo.StoredCount();

			if (cargo_count != 0) {
				/* Cargo names (fix pluralness) */
				DrawString(r.left, r.right, y, GetString(STR_VEHICLE_DETAILS_CARGO_FROM, u->cargo_type, cargo_count, u->cargo.GetFirstStation()));
				y += GetCharacterHeight(FontSize::Normal);
				feeder_share += u->cargo.GetFeederShare();
			}
		}
	}

	y += WidgetDimensions::scaled.vsep_normal;
	DrawString(r.left, r.right, y, GetString(STR_VEHICLE_INFO_FEEDER_CARGO_VALUE, feeder_share));
}


/** Measure the visible aircraft layers in lists and depots. Shadows belong to the viewport only. */
Rect GetAircraftGuiBounds(const Aircraft *v, EngineImageType image_type, const VehicleSpriteSeq &body, VehicleSpriteSeq &rotor)
{
	rotor.Clear();
	if (v->subtype != AIR_HELICOPTER) return body.GetGuiBounds();
	GetCustomRotorSprite(v, image_type, &rotor);
	if (!rotor.IsValid()) rotor.Set(SPR_ROTOR_STOPPED);
	return JoinVehicleLayers(body.GetGuiBounds(), rotor.GetGuiBounds().Translate(0, -ScaleSpriteTrad(ROTOR_Z_OFFSET)));
}

/**
 * Draws an image of an aircraft
 * @param v         Front vehicle
 * @param r         Rect to draw at
 * @param selection Selected vehicle to draw a frame around
 * @param image_type Context where the image is being drawn.
 */
void DrawAircraftImage(const Vehicle *v, const Rect &r, VehicleID selection, EngineImageType image_type)
{
	bool rtl = _current_text_dir == TD_RTL;

	VehicleSpriteSeq seq;
	v->GetImage(rtl ? Direction::E : Direction::W, image_type, &seq);

	VehicleSpriteSeq rotor;
	const Rect rect = GetAircraftGuiBounds(Aircraft::From(v), image_type, seq, rotor);
	int x = rtl ? r.right - rect.right : r.left - rect.left;
	/* This magic -1 offset is related to the sprite_y_offsets in build_vehicle_gui.cpp */
	int y = ScaleSpriteTrad(-1) + CentreBounds(r.top, r.bottom, 0);

	PaletteID pal = v->vehstatus.Test(VehState::Crashed) ? PALETTE_CRASH : GetVehiclePalette(v);
	seq.Draw(x, y, pal, v->vehstatus.Test(VehState::Crashed));

	/* Aircraft can store cargo in their shadow, show this if present. */
	const Vehicle *u = v->Next();
	assert(u != nullptr);
	int dx = 0;
	if (u->cargo_cap > 0 && u->cargo_type != v->cargo_type) {
		dx = GetLargestCargoIconSize().width / 2;
		DrawCargoIconOverlay(x + dx, y, u->cargo_type);
	}
	if (v->cargo_cap > 0) DrawCargoIconOverlay(x - dx, y, v->cargo_type);

	if (rotor.IsValid()) rotor.Draw(x, y - ScaleSpriteTrad(ROTOR_Z_OFFSET), PAL_NONE, false);
	if (v->index == selection) {
		Rect hr = rect.Translate(x, y);
		DrawFrameRect(hr.Expand(WidgetDimensions::scaled.bevel), Colours::White, FrameFlag::BorderOnly);
	}
}
