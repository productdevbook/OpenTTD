/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file ui_layout.h Geometry shared by interface controls and layout tests. */

#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

#include <algorithm>
#include <array>
#include "window_type.h"
#include "widgets/toolbar_widget.h"

/** Keep two complementary command groups accessible at every interface scale. */
struct MainToolbarLayout {
	static constexpr unsigned int commands = WID_TN_SWITCH_BAR;
	static constexpr unsigned int half = commands / 2;
	std::array<WidgetID, commands> buttons{};
	unsigned int count = 0;

	constexpr MainToolbarLayout(unsigned int width, unsigned int button_width, bool lower)
	{
		/* First entries are repeated on the other page as room becomes available.
		 * Present the selected commands in their usual left-to-right order. */
		constexpr std::array<WidgetID, half> upper = {
			WID_TN_PAUSE, WID_TN_FAST_FORWARD, WID_TN_ZOOM_IN, WID_TN_ZOOM_OUT,
			WID_TN_RAILS, WID_TN_ROADS, WID_TN_TRAMS, WID_TN_WATER, WID_TN_AIR, WID_TN_LANDSCAPE,
			WID_TN_TRAINS, WID_TN_ROADVEHS, WID_TN_SHIPS, WID_TN_AIRCRAFT, WID_TN_SMALL_MAP,
		};
		constexpr std::array<WidgetID, half> other = {
			WID_TN_SETTINGS, WID_TN_SAVE, WID_TN_TOWNS, WID_TN_STATIONS, WID_TN_FINANCES,
			WID_TN_COMPANIES, WID_TN_INDUSTRIES, WID_TN_MESSAGES, WID_TN_MUSIC_SOUND, WID_TN_HELP,
			WID_TN_SUBSIDIES, WID_TN_STORY, WID_TN_GOAL, WID_TN_GRAPHS, WID_TN_LEAGUE,
		};
		const unsigned int slots = width / std::max(1U, button_width);
		std::array<bool, commands> visible{};
		for (unsigned int i = 0; i < half; ++i) {
			visible[upper[i]] = !lower || slots >= commands || slots > half + 1 + i;
			visible[other[i]] = lower || slots >= commands || slots > half + 1 + i;
		}
		for (unsigned int i = 0; i < commands; ++i) {
			if (visible[i]) this->buttons[this->count++] = i;
		}
		if (slots < commands) this->buttons[this->count++] = WID_TN_SWITCH_BAR;
	}
};

/** Position a tooltip below or above the pointer, keeping its top visible even if it is too tall. */
constexpr int GetTooltipTop(int top, int bottom, int cursor_top, int cursor_bottom, int gap, int height)
{
	const int below = std::max(top, cursor_bottom + gap);
	if (below + height <= bottom) return below;
	return std::max(top, std::min(cursor_top - gap, bottom) - height);
}

#endif /* UI_LAYOUT_H */
