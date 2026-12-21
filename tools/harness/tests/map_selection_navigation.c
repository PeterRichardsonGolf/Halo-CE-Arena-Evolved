/*
MAP_SELECTION_NAVIGATION.C

The same tabs and scroll window for both layouts.
*/

#include "harness.h"
#include <wchar.h>

#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define PIN(a,b,c) MIN(MAX(a,b),c)

static short visible_rows;
#define config_changes() ((unsigned long)visible_rows)
#define config_string(key) (visible_rows == 5 ? "filmstrip" : "original")
#define MAXIMUM_ROWS 16
#define NUMBER_OF_GAME_DIFFICULTY_LEVELS 4

typedef struct { short x0, y0, x1, y1; } rectangle2d;
struct widget_instance
{
	char const *name;
	struct widget_instance *parent, *child, *next, *focused_child;
	boolean visible;
	short vertical_offset;
	struct { short number_of_sprite_frames, current_frame_index; } animation;
	struct { struct { short selected_index; } list; } parameters;
};
struct mcc_map_browser { short chosen, count; };
static struct mcc_map_browser mcc_solo_browsers[2], mcc_host_browsers[2];
static struct { short kind, first, chosen, step, map_count, category; boolean hosting, campaign; }
	level_list, map_list, mcc_solo_list, mcc_host_list;
/* (the fork's: its Forge and Daily kinds left out, as split screen's
campaign is (map_kind_allowed), so that the lists have upstream's three
formats; a kind set straight into the list's, map_kind_set's spinner) */
static int g_forge_session_enabled;
static boolean map_kinds_solo_list;
#define multiplayer_firefight_mode() FALSE
static boolean map_kind_singleplayer(short kind);
static boolean map_kind_allowed(short kind, boolean singleplayer, boolean forge_maps)
{
	return kind != 4 /* MAP_KIND_DAILY */ && kind != 5 /* MAP_KIND_FORGE */ &&
		(singleplayer || !map_kind_singleplayer(kind)) && (!map_kinds_solo_list || map_kind_singleplayer(kind));
}
#define map_kind_set(list, k) (strcmp((list)->name, "solo_level_select_list") ? \
	(void)(map_list.kind = (k), map_list.step = mcc_host_list.step = 0) : (void)(level_list.kind = (k)))
static short menu_panel_width(wchar_t const *text, boolean large, float scale)
{
	return (short)(8 * wcslen(text));
}

#define pc_menu_tag(tag) TRUE
#define CUSTOM_MAP_LIST_ROWS 9
#define ROW_TEXT_LENGTH 64
#define list_scrolls_at_end() FALSE
#define map_own_list(list) FALSE
#define text_set(widget,text) ((void)0)
static struct
{
	short bank_count, bank_shown, gametype_first, gametype_chosen;
	short bank[26];
	long gametypes[26];
} multiplayer;

static void gametype_bank_read(short bank)
{
	multiplayer.bank_shown = bank;
	multiplayer.bank_count = bank == 2 ? 0 : 26;
	multiplayer.gametype_first = multiplayer.gametype_chosen = 0;
}
#define ui_play_audio_feedback_sound(sound) ((void)0)
#define SOUND_ERROR 4
#define mcc_map_browser_open(browser,campaign) ((void)0)
#define map_kind_count(kind,...) 31
/* (the CE and MCC maps there are, by category: campaign's, multiplayer's) */
static short ce_maps[2] = { 31, 31 }, mcc_maps[2] = { 31, 31 };
#define custom_edition_maps_count(campaign) ce_maps[(campaign) ? 0 : 1]
#define mcc_maps_type_count(campaign) mcc_maps[(campaign) ? 0 : 1]
#define map_step_count() 31
#define map_step_open(list,step,entry) ((void)0)
#define map_list_update(list) ((void)0)
#define level_list_update(list) ((void)0)

#include "under_test.inc"

static void entry_name(short entry, wchar_t *text)
{
	text[0] = L'A' + entry;
	text[1] = 0;
}

static void check_navigation(char const *case_name, boolean solo)
{
	struct widget_instance screen = { solo ? "solo_level_select_screen" : "connected_map_select_wrapper" };
	struct widget_instance list = { solo ? "solo_level_select_list" : "mp_map_select_list_2", &screen };
	struct widget_instance rows[11] = { 0 };
	short i;

	screen.child = &list;
	list.child = rows;
	rows[0].name = "list_item_0";
	for (i = 1; i <= visible_rows; i++)
	{
		rows[i - 1].next = &rows[i];
		rows[i].name = "list_item_row";
		rows[i].parent = &list;
	}
	level_list.kind = MAP_KIND_SINGLEPLAYER;
	map_list.kind = MAP_KIND_MULTIPLAYER;
	map_list.hosting = TRUE;
	CASE("empty")
	{
		struct widget_instance bar = { "button_bar" }, ok = { "ok" }, back = { "back" };
		short first = 0;

		rows[visible_rows].next = &bar;
		bar.child = bar.focused_child = &ok;
		ok.next = &back;
		ok.visible = back.visible = TRUE;
		focus_row(&list, 1);
		CHECK(map_kind_rows_update(&list, &first, 0, entry_name) == NONE, "selected a missing map");
		CHECK(!ok.visible && back.visible && list.focused_child == &bar && bar.focused_child == &back,
			"empty category did not offer only Back");
		focus_row(&list, 1);
		CHECK(map_kind_rows_update(&list, &first, 1, entry_name) == 0, "lost selection after changing tabs");
		CHECK(ok.visible && bar.focused_child == &ok, "OK did not return with the maps");
	}
	CASE("styles")
	{
		struct widget_instance menus = { "menus_spinner", &rows[0] };
		char const *names[] = { "op_menus", "op_map_selection_layout", "op_map_thumbnail_style",
			"op_high_res_hud", "op_high_res_text", "op_widescreen_loading", "button_bar" };

		for (i = 0; i < 7; i++)
		{
			rows[i].name = names[i];
			rows[i].visible = TRUE;
			rows[i].parent = &list;
			rows[i].vertical_offset = i == 6 ? 414 : 73 + 30 * i;
			rows[i].next = i == 6 ? NULL : &rows[i + 1];
		}
		rows[0].child = &menus;
		focus_row(&list, 2);
		menus.parameters.list.selected_index = 1;
		menu_style_rows_show(&list);
		menu_style_rows_show(&list);
		CHECK(!rows[1].visible && !rows[2].visible && list.focused_child == rows, "Xbox kept a style row");
		CHECK(rows[3].vertical_offset == 103 && rows[5].vertical_offset == 163, "gap on Xbox");
		menus.parameters.list.selected_index = 0;
		menu_style_rows_show(&list);
		menu_style_rows_show(&list);
		CHECK(rows[1].visible && rows[2].visible, "PC did not restore both style rows");
		CHECK(rows[3].vertical_offset == 163 && rows[5].vertical_offset == 223, "PC rows moved");
		CHECK(rows[6].vertical_offset == 414, "styles moved the footer");
	}
	CASE("editor-empty")
	{
		struct widget_instance bar = { "playlist_button_bar" }, create = { "new" }, remove = { "delete" };
		struct widget_instance ok = { "playlist_button_ok" }, back = { "back" };
		short first = 0;

		list.name = "playlist_select_list";
		rows[visible_rows].next = &bar;
		bar.child = &create;
		bar.focused_child = &ok;
		create.next = &remove;
		remove.next = &ok;
		ok.next = &back;
		create.visible = remove.visible = ok.visible = back.visible = TRUE;
		map_kind_rows_update(&list, &first, 0, entry_name);
		CHECK(create.visible && back.visible && !ok.visible && !remove.visible, "wrong empty editor actions");
		CHECK(bar.focused_child == &create, "empty editor focused a hidden button");
		bar.focused_child = &back;
		map_kind_rows_update(&list, &first, 0, entry_name);
		CHECK(bar.focused_child == &back, "cannot reach Back from Create New");
		map_kind_rows_update(&list, &first, 1, entry_name);
		CHECK(ok.visible && remove.visible, "editor actions did not return with saved variants");
	}
	CASE("controller")
	{
		short *first = solo ? &level_list.first : &map_list.first;

		*first = 0;
		focus_row(&list, 1);
		for (i = 1; i < 31; i++)
		{
			CHECK(pc_menu_map_selection_button(&screen, _gamepad_binary_button_dpad_down), "lost focus at %d", i);
			CHECK(*first + focused_row(&list) - 1 == i, "missed entry %d", i);
		}
		CHECK(!pc_menu_map_selection_button(&screen, _gamepad_binary_button_dpad_down), "blocked footer");
		CHECK(pc_menu_map_selection_scroll(&screen, 50) && !*first && focused_row(&list) == 1, "wheel wrapped");
		CHECK(pc_menu_map_selection_button(&screen, _gamepad_analog_button_white), "left bumper");
		CHECK((solo ? level_list.kind : map_list.kind) == (solo ? MAP_KIND_MCC_SINGLEPLAYER :
			MAP_KIND_MCC_MULTIPLAYER), "wrong MCC category");
		CHECK(pc_menu_map_selection_button(&screen, _gamepad_analog_button_right_trigger) == !solo, "trigger");
		map_list.hosting = FALSE;
		CHECK(!pc_menu_map_selection_button(&screen, _gamepad_analog_button_left_trigger), "split-screen campaign");
	}
	if (!strcmp(case_name, "gametype") || !strcmp(case_name, "editor"))
	{
		if (solo)
			return;
		screen.name = "gametype_select_screen";
		list.name = !strcmp(case_name, "editor") ? "playlist_select_list" : "gametype_select_list_2";
		gametype_bank_read(GAMETYPE_BANK_STANDARD);
		for (i = 0; i < multiplayer.bank_count; i++)
		{
			multiplayer.bank[i] = multiplayer.bank_count - 1 - i;
			multiplayer.gametypes[i] = 100 + i;
		}
		focus_row(&list, 1);
		for (i = 1; i < multiplayer.bank_count; i++)
		{
			CHECK(pc_menu_map_selection_button(&screen, _gamepad_binary_button_dpad_down), "stopped at %d", i);
			CHECK(multiplayer.gametype_first + focused_row(&list) - 1 == i, "missed gametype %d", i);
		}
		if (!strcmp(case_name, "editor"))
		{
			CHECK(gametype_edit_profile(&list) == 100, "activated the previous gametype before redraw");
			list.focused_child = NULL;
			CHECK(gametype_edit_profile(&list) == 100, "lost selection on footer");
		}
		/* (the fork's four banks, STANDARD, OPENCE, CUSTOM and TAG
		INJECTION, each tab as wide as its words: OPENCE's middle) */
		{
			rectangle2d tab;

			gametype_selection_tabs();
			menu_map_selection_tab(TRUE, FALSE, 1, &tab);
			CHECK(pc_menu_map_selection_click(&screen, (tab.x0 + tab.x1) / 2, 86), "OpenCE tab");
		}
		CHECK(multiplayer.bank_shown == GAMETYPE_BANK_OPENCE && !multiplayer.gametype_first, "bank reset");
		CHECK(!pc_menu_map_selection_click(&screen, 200, 110), "unexpected second tab row");
		CHECK(pc_menu_map_selection_button(&screen, _gamepad_analog_button_black), "next bank");
		CHECK(multiplayer.bank_shown == GAMETYPE_BANK_CUSTOM && !multiplayer.bank_count, "empty custom bank");
		CHECK(gametype_edit_profile(&list) == NONE, "activated an empty bank");
		screen.name = "gametype_select_screen_wrapper";
		CHECK(pc_menu_map_selection_button(&screen, _gamepad_analog_button_black), "Tag Injection");
		CHECK(multiplayer.bank_shown == GAMETYPE_BANK_TAG_INJECTION, "bank after Custom");
		CHECK(pc_menu_map_selection_button(&screen, _gamepad_analog_button_black), "wrap from Tag Injection");
		CHECK(multiplayer.bank_shown == GAMETYPE_BANK_STANDARD && focused_row(&list) == 1, "return to Standard");
		CHECK(pc_menu_map_selection_scroll(&screen, -50), "gametype wheel");
		CHECK(multiplayer.gametype_first + visible_rows == multiplayer.bank_count, "last gametype");
	}
	CASE("difficulty")
	{
		rectangle2d top, bottom;

		if (solo)
			return;
		static short const campaigns[3] = { MAP_KIND_SINGLEPLAYER, MAP_KIND_CUSTOM_SINGLEPLAYER,
			MAP_KIND_MCC_SINGLEPLAYER };
		short format;

		for (format = 0; format < 3; format++)
		{
			i = campaigns[format];
			short *step = map_kind_mcc(i) ? &mcc_host_list.step : &map_list.step;

			map_list.kind = i;
			*step = MAP_STEP_DIFFICULTIES;
			CHECK(!pc_menu_map_selection_click(&screen, 209, 86), "hidden format tab");
			CHECK(!pc_menu_map_selection_click(&screen, 296, 110), "hidden multiplayer tab");
			CHECK(!pc_menu_map_selection_button(&screen, _gamepad_analog_button_black), "hidden bumper");
			CHECK(!pc_menu_map_selection_button(&screen, _gamepad_analog_button_left_trigger), "hidden trigger");
			CHECK(map_list.kind == i && *step == MAP_STEP_DIFFICULTIES, "left difficulty selection");
			pc_menu_map_selection_hit_bounds(&rows[1], &top);
			pc_menu_map_selection_hit_bounds(&rows[NUMBER_OF_GAME_DIFFICULTY_LEVELS], &bottom);
			CHECK(top.x0 == 51 && top.y0 == 78 && top.x1 == 283 && bottom.y1 == 209, "solo difficulty layout");
			*step = MAP_STEP_MAPS;
			CHECK(pc_menu_map_selection_button(&screen, _gamepad_analog_button_black), "bumper after Back");
			CHECK(map_list.kind == campaigns[(format + 1) % 3], "format after Back");
		}
	}
	CASE("pointer")
	{
		rectangle2d box = { 0 };
		short bottom = 0;

		CHECK(pc_menu_map_selection_click(&screen, 209, 86), "CE label");
		CHECK((solo ? level_list.kind : map_list.kind) == (solo ? MAP_KIND_CUSTOM_SINGLEPLAYER :
			MAP_KIND_CUSTOM_MULTIPLAYER), "CE selection");
		CHECK(pc_menu_map_selection_click(&screen, 128, 110) == !solo, "Campaign label");
		CHECK(!pc_menu_map_selection_click(&screen, 480, 110), "preview changed category");
		for (i = 1; i <= visible_rows; i++)
		{
			pc_menu_map_selection_hit_bounds(&rows[i], &box);
			CHECK(box.y0 >= bottom && box.y1 > box.y0 && box.x0 == 20 && box.x1 <= 400, "row %d", i);
			bottom = box.y1;
		}
		CHECK(bottom == PREVIEW_BOTTOM, "last hit box is off the bottom edge");
		screen.name = "gametype_select_screen";
		CHECK(!pc_menu_map_selection_click(&screen, 209, 86), "intercepted unrelated menu");
	}
}

int main(int argc, char **argv)
{
	char const *case_name = argv[1];
	short kind, chosen, first;

	CASE("tabs")
	{
		/* (upstream's kinds in its order, each format's campaign then its
		multiplayer: the fork's enum has its Daily and Forge between) */
		static short const kinds[6] = { MAP_KIND_SINGLEPLAYER, MAP_KIND_MULTIPLAYER, MAP_KIND_CUSTOM_SINGLEPLAYER,
			MAP_KIND_CUSTOM_MULTIPLAYER, MAP_KIND_MCC_SINGLEPLAYER, MAP_KIND_MCC_MULTIPLAYER };

		map_list.hosting = TRUE;
		for (kind = 0; kind < 6; kind++)
		{
			CHECK(map_kind_tab(kinds[kind], FALSE, FALSE, -1) == kinds[(kind + 4) % 6], "previous format changed category");
			/* (the bumpers pass YELO by, the tab after MCC that chooses nothing) */
			CHECK(map_kind_tab(kinds[kind], FALSE, FALSE, MENU_MAP_SELECTION_FORMATS) == kinds[(kind + 2) % 6],
				"next format changed category");
			CHECK(map_kind_tab(kinds[kind], FALSE, FALSE, 1) == MAP_KIND_CUSTOM_SINGLEPLAYER + kind % 2, "CE tab");
			CHECK(map_kind_tab(kinds[kind], FALSE, TRUE, 1) == kinds[kind | 1], "multiplayer tab");
			CHECK(map_kind_tab(kinds[kind], FALSE, TRUE, -1) == kinds[kind ^ 1], "left trigger");
			CHECK(map_kind_tab(kinds[kind], FALSE, TRUE, 2) == kinds[kind ^ 1], "right trigger");
		}
		/* (a source whose maps are all multiplayer: no category tabs there,
		and a format tab from a campaign list lands on its multiplayer maps) */
		map_list.kind = MAP_KIND_MCC_MULTIPLAYER;
		CHECK(map_selection_categories(FALSE), "MCC with both kinds has categories");
		mcc_maps[0] = 0;
		CHECK(!map_selection_categories(FALSE), "MCC multiplayer alone has categories");
		CHECK(map_kind_tab(MAP_KIND_SINGLEPLAYER, FALSE, FALSE, 2) == MAP_KIND_MCC_MULTIPLAYER, "empty MCC campaign chosen");
		mcc_maps[0] = 31;
		map_list.kind = MAP_KIND_FORGE;
		CHECK(!map_selection_categories(FALSE), "FORGE has categories");
		map_list.kind = MAP_KIND_MULTIPLAYER;
		CHECK(map_selection_categories(FALSE), "XBOX lost its categories");
		/* (YELO shown greyed after MCC: a click on it chooses nothing) */
		{
			struct widget_instance screen = { "connected_map_select_wrapper" };
			struct widget_instance list = { "mp_map_select_list_2", &screen };

			screen.child = &list;
			map_list.kind = MAP_KIND_MULTIPLAYER;
			map_selection_format_tabs(FALSE, map_list.kind);
			CHECK(menu_map_selection_format_count() == 4 && menu_map_selection_format_disabled(3) &&
				!menu_map_selection_format_disabled(2), "YELO tab");
			CHECK(map_selection_change(&screen, FALSE, 3) && map_list.kind == MAP_KIND_MULTIPLAYER, "YELO chose a kind");
		}
		/* (more tabs than fit: the window follows the one selected, those
		scrolled away have no place, the ones shown stay between the glyphs) */
		{
			static wchar_t const *const many[6] =
				{ L"XBOX", L"CUSTOM EDITION", L"MCC", L"YELO", L"FORGE MAPS", L"DAILY CHALLENGES" };
			short selected, tab;

			for (selected = 0; selected < 6; selected++)
			{
				short shown = 0, right = -32768;

				menu_map_selection_formats(many, 6, selected, 0);
				for (tab = 0; tab < 6; tab++)
				{
					rectangle2d box;

					menu_map_selection_tab(FALSE, FALSE, tab, &box);
					if (box.x1 <= box.x0)
						continue;
					CHECK(box.x0 >= right && box.x0 >= 210 - 144 && box.x1 <= 210 + 144, "tab %d placed", tab);
					right = box.x1;
					shown++;
				}
				{
					rectangle2d box;

					menu_map_selection_tab(FALSE, FALSE, selected, &box);
					CHECK(box.x1 > box.x0, "selected tab %d scrolled away", selected);
				}
				CHECK(shown >= 2 && shown < 6, "%d tabs shown", shown);
			}
		}
	}
	for (visible_rows = 5; visible_rows <= 10; visible_rows += 5)
	{
		check_navigation(case_name, TRUE);
		check_navigation(case_name, FALSE);
		CASE("scroll")
		{
			first = 0;
			for (chosen = 0; chosen < 31; chosen++)
			{
				first = map_kind_scroll(first, chosen, 31);
				CHECK(first == MAX(0, chosen + 1 - visible_rows), "scrolling down at %d", chosen);
			}
			while (--chosen >= 0)
			{
				first = map_kind_scroll(first, chosen, 31);
				CHECK(first == MIN(chosen, 31 - visible_rows), "scrolling up at %d", chosen);
			}
		}
		CASE("folder")
		{
			CHECK(map_kind_scroll(7, 7, 30) == 7, "moved first folder on return");
			CHECK(map_kind_scroll(7, 6 + visible_rows, 30) == 7, "moved last folder on return");
			CHECK(map_kind_scroll(7, 2, 3) == 0, "catalog shrank");
			CHECK(map_kind_scroll(7, 0, 0) == 0, "empty catalog");
		}
	}
	return 0;
}
