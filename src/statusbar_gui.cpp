/*
 * Modified 2026-12-28: add local landscape controls to the date panel.
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file statusbar_gui.cpp The GUI for the bottom status bar. */

#include "stdafx.h"
#include "core/backup_type.hpp"
#include "gfx_func.h"
#include "palette_func.h"
#include "day_night.h"
#include "timer/timer_game_tick.h"
#include "dropdown_type.h"
#include "dropdown_func.h"
#include "settings_gui.h"
#include "newgrf.h"
#include "blitter/factory.hpp"
#include "news_func.h"
#include "company_func.h"
#include "string_func.h"
#include "strings_func.h"
#include "company_base.h"
#include "tilehighlight_func.h"
#include "news_gui.h"
#include "company_gui.h"
#include "window_gui.h"
#include "saveload/saveload_func.h"
#include "window_func.h"
#include "statusbar_gui.h"
#include "toolbar_gui.h"
#include "core/geometry_func.hpp"
#include "zoom_func.h"
#include "timer/timer.h"
#include "timer/timer_game_calendar.h"
#include "timer/timer_window.h"

#include "widgets/statusbar_widget.h"

#include "table/strings.h"
#include "table/sprites.h"

#include "safeguards.h"

static bool DrawScrollingStatusText(const NewsItem &ni, int scroll_pos, int left, int right, int top, int bottom)
{
	/* Replace newlines and the likes with spaces. */
	std::string message = StrMakeValid(ni.GetStatusText(), StringValidationSetting::ReplaceTabCrNlWithSpace);

	DrawPixelInfo tmp_dpi;
	if (!FillDrawPixelInfo(&tmp_dpi, left, top, right - left, bottom)) return true;

	int width = GetStringBoundingBox(message).width;
	int pos = (_current_text_dir == TD_RTL) ? (scroll_pos - width) : (right - scroll_pos - left);

	AutoRestoreBackup dpi_backup(_cur_dpi, &tmp_dpi);
	DrawString(pos, INT16_MAX, 0, message, TextColour::LightBlue, AlignmentH::ForceLeft);

	return (_current_text_dir == TD_RTL) ? (pos < right - left) : (pos + width > 0);
}

/** Draw a small sun, sunset or crescent next to the date, aligned to the GUI pixel grid. */
static void DrawSkyIndicator(Rect &text, const Rect &panel)
{
	const int gap = ScaleGUITrad(14);
	const int size = ScaleGUITrad(9);
	if (text.Width() < gap || panel.Height() < size) return;
	const bool rtl = _current_text_dir == TD_RTL;
	const int left = rtl ? text.right - size : text.left + ScaleGUITrad(1);
	const int top = CentreBounds(panel.top, panel.bottom, size);
	if (rtl) text.right -= gap;
	else text.left += gap;

	const auto darkness = BlitterFactory::GetCurrentBlitter()->GetScreenDepth() == 32 ?
		LandscapeDarkness(_settings_client.gui.day_night, TimerGameTick::counter) : 0;
	constexpr uint16_t sun[] = {0x010, 0x092, 0x038, 0x07c, 0x17d, 0x07c, 0x038, 0x092, 0x010};
	constexpr uint16_t dusk[] = {0x000, 0x010, 0x082, 0x038, 0x07c, 0x000, 0x1ff, 0x000, 0x07c};
	constexpr uint16_t moon[] = {0x038, 0x01c, 0x00e, 0x00e, 0x00e, 0x11e, 0x0fc, 0x078, 0x000};
	const auto *icon = darkness < 16 ? sun : darkness < 48 ? dusk : moon;
	const auto colour = GetColourGradient(darkness < 16 ? Colours::Yellow : darkness < 48 ? Colours::Orange : Colours::Cream, Shade::Lighter);
	for (int y = 0; y < 9; ++y) {
		for (int x = 0; x < 9; ++x) {
			if ((icon[y] & (1U << x)) == 0) continue;
			GfxFillRect(left + ScaleGUITrad(x), top + ScaleGUITrad(y), left + ScaleGUITrad(x + 1) - 1, top + ScaleGUITrad(y + 1) - 1, colour);
		}
	}
}

struct StatusBarWindow : Window {
	bool saving = false;
	int ticker_scroll = TICKER_STOP;

	static const int TICKER_STOP    = 1640; ///< scrolling is finished when counter reaches this value
	static const int COUNTER_STEP   =    2; ///< this is subtracted from active counters every tick
	static constexpr auto REMINDER_START = std::chrono::milliseconds(1350); ///< time in ms for reminder notification (red dot on the right) to stay

	StatusBarWindow(WindowDesc &desc) : Window(desc)
	{
		this->InitNested();
		this->flags.Reset(WindowFlag::WhiteBorder);
		PositionStatusbar(this);
	}

	Point OnInitialPosition([[maybe_unused]] int16_t sm_width, [[maybe_unused]] int16_t sm_height, [[maybe_unused]] int window_number) override
	{
		Point pt = { 0, _screen.height - sm_height };
		return pt;
	}

	void FindWindowPlacementAndResize(int, int def_height, bool allow_resize) override
	{
		Window::FindWindowPlacementAndResize(_toolbar_width, def_height, allow_resize);
	}

	void UpdateWidgetSize(WidgetID widget, Dimension &size, [[maybe_unused]] const Dimension &padding, [[maybe_unused]] Dimension &fill, [[maybe_unused]] Dimension &resize) override
	{
		Dimension d;
		switch (widget) {
			case WID_S_LEFT:
				d = GetStringBoundingBox(GetString(STR_JUST_DATE_LONG, GetParamMaxValue(TimerGameCalendar::DateAtStartOfYear(CalendarTime::MAX_YEAR).base())));
				d.width += ScaleGUITrad(14);
				break;

			case WID_S_RIGHT: {
				Money max_money = UINT32_MAX;
				for (const Company *c : Company::Iterate()) max_money = std::max(abs(c->money), max_money);
				d = GetStringBoundingBox(GetString(STR_JUST_CURRENCY_LONG, max_money));
				d.width += WidgetDimensions::scaled.hsep_wide;
				break;
			}

			default:
				return;
		}

		d.width += padding.width;
		d.height += padding.height;
		size = maxdim(d, size);
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		Rect tr = r.Shrink(WidgetDimensions::scaled.framerect, RectPadding::zero);
		tr.top = CentreBounds(r.top, r.bottom, GetCharacterHeight(FontSize::Normal));
		switch (widget) {
			case WID_S_LEFT:
				DrawSkyIndicator(tr, r);
				DrawString(tr, GetString(STR_JUST_DATE_LONG, TimerGameCalendar::date), TextColour::White, AlignmentH::Centre);
				break;

			case WID_S_RIGHT: {
				if (_local_company == COMPANY_SPECTATOR) {
					DrawString(tr, STR_STATUSBAR_SPECTATOR, TextColour::FromString, AlignmentH::Centre);
				} else if (_settings_game.difficulty.infinite_money) {
					DrawString(tr, STR_STATUSBAR_INFINITE_MONEY, TextColour::FromString, AlignmentH::Centre);
				} else {
					/* Draw company money, if any */
					const Company *c = Company::GetIfValid(_local_company);
					if (c != nullptr) {
						DrawString(tr, GetString(STR_JUST_CURRENCY_LONG, c->money), TextColour::White, AlignmentH::Centre);
					}
				}
				break;
			}

			case WID_S_MIDDLE:
				/* Draw status bar */
				if (this->saving) { // true when saving is active
					DrawString(tr, STR_STATUSBAR_SAVING_GAME, TextColour::FromString, {AlignmentH::Centre, AlignmentV::Middle});
				} else if (_do_autosave) {
					DrawString(tr, STR_STATUSBAR_AUTOSAVE, TextColour::FromString, AlignmentH::Centre);
				} else if (_pause_mode.Any()) {
					StringID msg = _pause_mode.Test(PauseMode::LinkGraph) ? STR_STATUSBAR_PAUSED_LINK_GRAPH : STR_STATUSBAR_PAUSED;
					DrawString(tr, msg, TextColour::FromString, AlignmentH::Centre);
				} else if (this->ticker_scroll < TICKER_STOP && GetStatusbarNews() != nullptr && !GetStatusbarNews()->headline.empty()) {
					/* Draw the scrolling news text */
					if (!DrawScrollingStatusText(*GetStatusbarNews(), ScaleGUITrad(this->ticker_scroll), tr.left, tr.right, tr.top, tr.bottom)) {
						InvalidateWindowData(WindowClass::Statusbar, 0, SBI_NEWS_DELETED);
						if (Company::IsValidID(_local_company)) {
							/* This is the default text */
							DrawString(tr, GetString(STR_STATUSBAR_COMPANY_NAME, _local_company), TextColour::FromString, AlignmentH::Centre);
						}
					}
				} else {
					if (Company::IsValidID(_local_company)) {
						/* This is the default text */
						DrawString(tr, GetString(STR_STATUSBAR_COMPANY_NAME, _local_company), TextColour::FromString, AlignmentH::Centre);
					}
				}

				if (!this->reminder_timeout.HasFired()) {
					Dimension icon_size = GetSpriteSize(SPR_UNREAD_NEWS);
					DrawSprite(SPR_UNREAD_NEWS, PAL_NONE, tr.right - icon_size.width, CentreBounds(r.top, r.bottom, icon_size.height));
				}
				break;
		}
	}

	/**
	 * Some data on this window has become invalid.
	 * @param data Information about the changed data.
	 * @param gui_scope Whether the call is done from GUI scope. You may not do everything when not in GUI scope. See #InvalidateWindowData() for details.
	 */
	void OnInvalidateData([[maybe_unused]] int data = 0, [[maybe_unused]] bool gui_scope = true) override
	{
		if (!gui_scope) return;
		switch (data) {
			default: NOT_REACHED();
			case SBI_SAVELOAD_START:  this->saving = true;  break;
			case SBI_SAVELOAD_FINISH: this->saving = false; break;
			case SBI_SHOW_TICKER:     this->ticker_scroll = 0; break;
			case SBI_SHOW_REMINDER:   this->reminder_timeout.Reset(); break;
			case SBI_NEWS_DELETED:
				this->ticker_scroll    =   TICKER_STOP; // reset ticker ...
				this->reminder_timeout.Abort(); // ... and reminder
				break;
		}
	}

	void ShowLandscapeMenu()
	{
		DropDownList list;
		const bool lighting = BlitterFactory::GetCurrentBlitter()->GetScreenDepth() == 32;
		for (int i = 0; i < LIGHTING_CHOICES; ++i) {
			list.push_back(MakeDropDownListCheckedItem(i == _settings_client.gui.day_night, STR_CONFIG_SETTING_DAY_NIGHT_DAY + i, i, !lighting));
		}
		list.push_back(MakeDropDownListDividerItem());
		const bool seasons = _loaded_newgrf_features.seasonal_trees != 0 && _settings_game.game_creation.landscape == LandscapeType::Temperate;
		for (int i = 0; i < SEASON_CHOICES; ++i) {
			list.push_back(MakeDropDownListCheckedItem(i == _settings_client.gui.tree_season, STR_CONFIG_SETTING_TREE_SEASON_CALENDAR + i, LIGHTING_CHOICES + i, !seasons));
		}
		const Rect anchor = this->GetWidget<NWidgetBase>(WID_S_LEFT)->GetCurrentRect();
		ShowDropDownListAt(this, std::move(list), -1, WID_S_LEFT, anchor, Colours::Cream);
		this->LowerWidget(WID_S_LEFT);
		this->SetWidgetDirty(WID_S_LEFT);
	}

	bool OnTooltip(Point, WidgetID widget, TooltipCloseCondition) override
	{
		return widget == WID_S_LEFT && this->FindChildWindow(WindowClass::DropdownMenu) != nullptr;
	}

	void OnDropdownSelect(WidgetID widget, int index, int) override
	{
		if (widget != WID_S_LEFT || index < 0 || index >= LIGHTING_CHOICES + SEASON_CHOICES) return;
		const bool season = index >= LIGHTING_CHOICES;
		SetLandscapeChoice(season, season ? index - LIGHTING_CHOICES : index);
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		switch (widget) {
			case WID_S_LEFT:   this->ShowLandscapeMenu(); break;
			case WID_S_MIDDLE: ShowLastNewsMessage(); break;
			case WID_S_RIGHT:  if (_local_company != COMPANY_SPECTATOR) ShowCompanyFinances(_local_company); break;
			default: ResetObjectToPlace();
		}
	}

	/** Move information on the ticker slowly from one side to the other. */
	const IntervalTimer<TimerWindow> ticker_scroll_interval = {std::chrono::milliseconds(15), [this](uint count) {
		if (_pause_mode.Any()) return;

		if (this->ticker_scroll < TICKER_STOP) {
			this->ticker_scroll += count;
			this->SetWidgetDirty(WID_S_MIDDLE);
		}
	}};

	TimeoutTimer<TimerWindow> reminder_timeout = {REMINDER_START, [this]() {
		this->SetWidgetDirty(WID_S_MIDDLE);
	}};

	const IntervalTimer<TimerGameCalendar> daily_interval = {{TimerGameCalendar::Trigger::Day, TimerGameCalendar::Priority::None}, [this](auto) {
		this->SetWidgetDirty(WID_S_LEFT);
	}};
};

static constexpr std::initializer_list<NWidgetPart> _nested_main_status_widgets = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_PANEL, Colours::DarkBlue, WID_S_LEFT), SetMinimalSize(140, 14), SetToolTip(STR_STATUSBAR_TOOLTIP_LANDSCAPE), EndContainer(),
		NWidget(WWT_PUSHBTN, Colours::DarkBlue, WID_S_MIDDLE), SetMinimalSize(40, 12), SetToolTip(STR_STATUSBAR_TOOLTIP_SHOW_LAST_NEWS), SetResize(1, 0),
		NWidget(WWT_PUSHBTN, Colours::DarkBlue, WID_S_RIGHT), SetMinimalSize(140, 12),
	EndContainer(),
};

/** Window definition for the main status bar. */
static WindowDesc _main_status_desc(
	WindowPosition::Manual, {}, 0, 0,
	WindowClass::Statusbar, WindowClass::None,
	{WindowDefaultFlag::NoFocus, WindowDefaultFlag::NoClose},
	_nested_main_status_widgets
);

/**
 * Checks whether the news ticker is currently being used.
 * @return \c true iff the status bar exists and the ticker is in use.
 */
bool IsNewsTickerShown()
{
	const StatusBarWindow *w = dynamic_cast<StatusBarWindow*>(FindWindowById(WindowClass::Statusbar, 0));
	return w != nullptr && w->ticker_scroll < StatusBarWindow::TICKER_STOP;
}

/**
 * Show our status bar.
 */
void ShowStatusBar()
{
	new StatusBarWindow(_main_status_desc);
}
