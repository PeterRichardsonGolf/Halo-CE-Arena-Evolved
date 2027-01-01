/*
MENU_WORKSHOP.C

BROWSE WORKSHOP (Mods > MCC MAPS > STEAM WORKSHOP): the Halo 1 Workshop on
the Mods screen, laid out and used as Community Maps is
(menu_community_maps.c, whose rows, buttons, progress bar and search box it
draws with). What it lists and downloads is steam_downloads.c's
(steam_browse_*): the items in sight are here, the rest are fetched as they
come into sight, and downloads go on while the player browses.
*/

#include "cseries.h"
#include "community_maps.h"
#include "menu_community_maps.h"
#include "menu_workshop.h"
#include "menu_mods.h"
#include "menu_button_glyphs.h"
#include "menu_map_selection.h"
#include "menu_map_vote.h"
#include "mcc_maps.h"
#include "../src/p2p.h"
#include "../src/steam_downloads.h"
#include "input/input.h"
#include "interface/ui_widget.h"
#include "cutscene/cinematics.h"
#include "rasterizer/rasterizer.h"
#include "text/unicode.h"
#include <stdio.h>
#include <string.h>

#define MAP_BLUE 0xFF2896FFUL
#define MAP_LIGHT 0xFFBDDFFFUL
#define MAP_GREEN 0xFF90FF70UL
#define MAP_YELLOW 0xFFFFD15AUL

#define NOTICE_MILLISECONDS 3000
#define PICTURE_RETRY_MILLISECONDS 100

unsigned long system_milliseconds(void);

enum { BROWSE, FILTERS, DETAILS, DOWNLOAD, MANAGE, PROGRESS, FAILED, REMOVE };
enum { SHOW, SORT, DEFAULTS, APPLY, CANCEL };
/* what a click does besides choosing a row (its place) */
enum { PREVIOUS_PAGE = -1, NEXT_PAGE = -2, RESET_FILTERS = -3 };

static struct
{
	boolean open;
	short dialog, option;
	/* (its places alone: community_first and community_move) */
	struct community_catalogue list;
	struct steam_browse_filter filter, draft;
	/* the item a dialog is about, as last seen */
	struct steam_browse_item subject;
	/* the last download and removal told of (steam_browse_status's) */
	unsigned finished;
	boolean removing;
	wchar_t const *notice;
	unsigned long notice_at;
	struct
	{
		unsigned long long id;
		boolean done;
		unsigned long tried_at;
		struct mod_picture picture;
	} pictures[MOD_ROWS];
	short next_picture;
	short targets;
	struct
	{
		rectangle2d box;
		short action;
	} target[32];
} workshop;

static void dialog(short kind)
{
	workshop.dialog = kind;
	workshop.option = kind == FILTERS ? APPLY : 0;
	workshop.targets = 0;
}

static void notice(wchar_t const *text)
{
	workshop.notice = text;
	workshop.notice_at = system_milliseconds();
}

void menu_workshop_open(void)
{
	workshop.open = TRUE;
	dialog(BROWSE);
	workshop.finished = steam_browse_status()->finished;
	workshop.removing = FALSE;
	steam_browse_open();
}

/* (the filters and the place are kept for the next time) */
void menu_workshop_reset(void)
{
	short i;

	if (!workshop.open)
		return;
	workshop.open = FALSE;
	steam_browse_close();
	for (i = 0; i < NUMBEROF(workshop.pictures); i++)
		mods_picture_dispose(&workshop.pictures[i].picture);
	memset(workshop.pictures, 0, sizeof(workshop.pictures));
	workshop.next_picture = 0;
	workshop.notice = NULL;
	dialog(BROWSE);
}

boolean menu_workshop_dialog(void)
{
	return workshop.dialog != BROWSE;
}

short menu_workshop_category(void)
{
	return (short)workshop.filter.type;
}

static void refilter(void)
{
	workshop.targets = 0;
	workshop.list.chosen = 0;
	steam_browse_filter(&workshop.filter);
}

static void reset_filters(void)
{
	memset(&workshop.filter, 0, sizeof(workshop.filter));
	refilter();
}

void menu_workshop_query(char const *text)
{
	size_t length;

	while (*text == ' ')
		text++;
	memset(workshop.filter.search, 0, sizeof(workshop.filter.search));
	snprintf(workshop.filter.search, sizeof(workshop.filter.search), "%s", text);
	length = strlen(workshop.filter.search);
	while (length && workshop.filter.search[length - 1] == ' ')
		workshop.filter.search[--length] = 0;
	refilter();
}

/* ---------- input */

static void filter_option(short option, short step)
{
	struct steam_browse_filter *draft = &workshop.draft;

	switch (option)
	{
	case SHOW:
		draft->installed = !draft->installed;
		break;
	case SORT:
		draft->sort = (draft->sort + STEAM_BROWSE_SORTS + step) % STEAM_BROWSE_SORTS;
		break;
	case DEFAULTS:
		draft->installed = draft->sort = 0;
		break;
	case APPLY:
		if (memcmp(&workshop.filter, draft, sizeof(*draft)))
		{
			workshop.filter = *draft;
			refilter();
		}
		dialog(BROWSE);
		break;
	case CANCEL:
		dialog(BROWSE);
		break;
	}
}

static struct steam_browse_item const *chosen_item(void)
{
	return workshop.list.matches ? steam_browse_item(workshop.list.chosen) : NULL;
}

static boolean busy(struct steam_browse_item const *item)
{
	return item->state == STEAM_BROWSE_QUEUED || item->state == STEAM_BROWSE_DOWNLOADING;
}

static boolean installed(struct steam_browse_item const *item)
{
	return item->state == STEAM_BROWSE_INSTALLED || item->state == STEAM_BROWSE_UPDATE;
}

static void choose_item(void)
{
	struct steam_browse_item const *item = chosen_item();

	if (item)
	{
		workshop.subject = *item;
		workshop.notice = NULL;
		dialog(busy(item) ? PROGRESS : installed(item) ? MANAGE : DOWNLOAD);
	}
	else if (!workshop.list.matches && !steam_browse_status()->loading)
		reset_filters();
}

static void start_download(void)
{
	dialog(steam_browse_download(workshop.subject.id) ? PROGRESS : FAILED);
}

static void remove_item(void)
{
	if (workshop.dialog == MANAGE)
		dialog(REMOVE);
	else
	{
		notice(steam_downloads_remove_item(workshop.subject.id) ? L"Removing..." : L"Another item is being removed");
		dialog(BROWSE);
	}
}

static void cancel_download(void)
{
	steam_browse_cancel(workshop.subject.id);
	notice(L"Download cancelled");
	dialog(BROWSE);
}

static void filters_button(short button)
{
	short step = button == _gamepad_binary_button_dpad_left || button == _gamepad_binary_button_dpad_up ? -1 : 1;

	switch (button)
	{
	case _gamepad_analog_button_y:
		filter_option(DEFAULTS, 1);
		break;
	case _gamepad_analog_button_x:
		filter_option(APPLY, 1);
		break;
	case _gamepad_binary_button_dpad_up:
	case _gamepad_binary_button_dpad_down:
		if (workshop.option >= DEFAULTS)
			workshop.option = step < 0 ? SORT : SHOW;
		else if (workshop.option + step < SHOW || workshop.option + step > SORT)
			workshop.option = APPLY;
		else
			workshop.option += step;
		break;
	case _gamepad_binary_button_dpad_left:
	case _gamepad_binary_button_dpad_right:
		if (workshop.option >= DEFAULTS)
			workshop.option = DEFAULTS + (workshop.option - DEFAULTS + step + 3) % 3;
		else
			filter_option(workshop.option, step);
		break;
	case _gamepad_analog_button_a:
	case _gamepad_binary_button_start:
		filter_option(workshop.option, 1);
		break;
	}
}

static void dialog_button(short button)
{
	if (button == _gamepad_analog_button_b || button == _gamepad_binary_button_back)
		dialog(BROWSE);
	else if (workshop.dialog == FILTERS)
		filters_button(button);
	else if (button == _gamepad_analog_button_x)
	{
		if (workshop.dialog == MANAGE)
			remove_item();
		else if (workshop.dialog == PROGRESS)
			cancel_download();
	}
	else if (button == _gamepad_analog_button_a)
	{
		if (workshop.dialog == MANAGE || (workshop.dialog == DOWNLOAD && workshop.subject.state != STEAM_BROWSE_NO_FILES))
			start_download();
		else if (workshop.dialog == REMOVE)
			remove_item();
		else
			dialog(BROWSE);
	}
	else if (button == _gamepad_binary_button_start && (workshop.dialog == DETAILS || workshop.dialog == PROGRESS))
		dialog(BROWSE);
}

static void move_selection(long step, boolean page, boolean wrap)
{
	community_move(&workshop.list, step, menu_map_selection_rows(), page, wrap);
}

boolean menu_workshop_scroll(short steps)
{
	if (!menu_workshop_dialog())
		move_selection(-(long)steps, FALSE, FALSE);
	return TRUE;
}

/* B, and the bumpers, are the screen's own (menu_mods.c): back to the hub */
boolean menu_workshop_button(short button)
{
	if (menu_workshop_dialog())
	{
		dialog_button(button);
		return TRUE;
	}
	switch (button)
	{
	case _gamepad_analog_button_b:
	case _gamepad_binary_button_back:
	case _gamepad_analog_button_black:
	case _gamepad_analog_button_white:
		return FALSE;
	case _gamepad_analog_button_left_trigger:
	case _gamepad_analog_button_right_trigger:
		workshop.filter.type = (workshop.filter.type + (button == _gamepad_analog_button_left_trigger ? 2 : 1)) % 3;
		refilter();
		break;
	case _gamepad_binary_button_dpad_up:
	case _gamepad_binary_button_dpad_down:
		move_selection(button == _gamepad_binary_button_dpad_up ? -1 : 1, FALSE, TRUE);
		break;
	case _gamepad_binary_button_dpad_left:
	case _gamepad_binary_button_dpad_right:
		move_selection(button == _gamepad_binary_button_dpad_left ? -1 : 1, !menu_xbox_selection(), TRUE);
		break;
	case _gamepad_analog_button_x:
		workshop.draft = workshop.filter;
		dialog(FILTERS);
		break;
	case _gamepad_analog_button_y:
		if (*workshop.filter.search)
			menu_workshop_query("");
		else
			menu_community_search_open(workshop.filter.search);
		break;
	case _gamepad_analog_button_a:
		choose_item();
		break;
	case _gamepad_binary_button_start:
		if (chosen_item())
		{
			workshop.subject = *chosen_item();
			dialog(DETAILS);
		}
		break;
	}
	return TRUE;
}

static void note_choice(rectangle2d box, point2d offset, short action)
{
	if (workshop.targets < NUMBEROF(workshop.target))
	{
		offset_rectangle2d(&box, -offset.x, -offset.y);
		workshop.target[workshop.targets].box = box;
		workshop.target[workshop.targets++].action = action;
	}
}

boolean menu_workshop_click(short x, short y)
{
	short i;

	for (i = 0; i < workshop.targets; i++)
	{
		rectangle2d box = workshop.target[i].box;
		short action = workshop.target[i].action;

		if (x < box.x0 || x >= box.x1 || y < box.y0 || y >= box.y1)
			continue;
		if (workshop.dialog == FILTERS)
		{
			workshop.option = action;
			filter_option(action, 1);
		}
		else if (workshop.dialog != BROWSE)
			return TRUE;
		else if (action == PREVIOUS_PAGE || action == NEXT_PAGE)
			move_selection(action == PREVIOUS_PAGE ? -1 : 1, TRUE, TRUE);
		else if (action == RESET_FILTERS)
			reset_filters();
		else if (action == workshop.list.chosen)
			choose_item();
		else if (action >= 0 && action < workshop.list.matches)
			workshop.list.chosen = action;
		return TRUE;
	}
	return FALSE;
}

/* ---------- pictures */

/* The game thread owns a screenful of textures. The picture's pixels are
copied out once, when the Steam client has them. */
static struct mod_picture *item_picture(struct steam_browse_item const *item)
{
	static unsigned char rgba[STEAM_BROWSE_PICTURE_WIDTH * STEAM_BROWSE_PICTURE_HEIGHT * 4];
	unsigned long now = system_milliseconds();
	int width, height, state;
	short i;

	for (i = 0; i < NUMBEROF(workshop.pictures) && workshop.pictures[i].id != item->id; i++)
	{
	}
	if (i == NUMBEROF(workshop.pictures))
	{
		i = workshop.next_picture;
		workshop.next_picture = (short)((i + 1) % NUMBEROF(workshop.pictures));
		mods_picture_dispose(&workshop.pictures[i].picture);
		memset(&workshop.pictures[i], 0, sizeof(workshop.pictures[i]));
		workshop.pictures[i].id = item->id;
		workshop.pictures[i].tried_at = now - PICTURE_RETRY_MILLISECONDS;
	}
	if (!workshop.pictures[i].done && now - workshop.pictures[i].tried_at >= PICTURE_RETRY_MILLISECONDS)
	{
		workshop.pictures[i].tried_at = now;
		state = steam_browse_picture(item->id, rgba, &width, &height);
		workshop.pictures[i].done = state != 0;
		if (state > 0)
			mods_picture_create(&workshop.pictures[i].picture, rgba, (unsigned long)width, (unsigned long)height);
	}
	return &workshop.pictures[i].picture;
}

static void picture(struct steam_browse_item const *item, rectangle2d box, short style, rectangle2d const *join)
{
	struct mod_picture *entry = item ? item_picture(item) : NULL;

	if (entry && entry->bitmap)
		mods_picture_draw(entry, box, style, join);
	else
		menu_map_thumbnail(NULL, &box, style, join ? join->y0 : 0, join ? join->y1 : 0);
	menu_panel_map_glyph(box, P2P_MAP_MCC, 0xFFFFFFFF, TRUE);
}

/* ---------- an item's words */

static void size_words(unsigned long long bytes, char *text, short length)
{
	/* (in tenths) */
	unsigned long tenths = (unsigned long)((bytes * 10 + 524288) / 1048576);

	if (!bytes)
		snprintf(text, length, "Unknown");
	else if (tenths >= 10240)
		snprintf(text, length, "%lu.%lu GB", tenths / 10240, tenths % 10240 / 1024);
	else if (!tenths)
		snprintf(text, length, "<0.1 MB");
	else
		snprintf(text, length, "%lu.%lu MB", tenths / 10, tenths % 10);
}

static void date_words(unsigned long seconds, char *text, short length)
{
	static char const months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
	/* (the civil date of the days since 1970, in eras of 400 years) */
	unsigned long days = seconds / 86400 + 719468;
	unsigned long era = days / 146097, day = days % 146097;
	unsigned long year = (day - day / 1460 + day / 36524 - day / 146096) / 365;
	unsigned long month;

	if (!seconds)
	{
		snprintf(text, length, "Unknown");
		return;
	}
	day -= 365 * year + year / 4 - year / 100;
	month = (5 * day + 2) / 153;
	day -= (153 * month + 2) / 5;
	month = month < 10 ? month + 2 : month - 10;
	snprintf(text, length, "%.3s %lu, %lu", months + 3 * month, day + 1, year + era * 400 + (month < 2));
}

static short percent(struct steam_browse_status const *status)
{
	return status->size ? (short)MIN(100, status->done * 100 / status->size) : 0;
}

static void state_text(struct steam_browse_item const *item, rectangle2d box, boolean card)
{
	struct steam_browse_status const *status = steam_browse_status();
	short alignment = card ? MENU_PANEL_LEFT : MENU_PANEL_RIGHT;
	char text[32];
	wchar_t wide[32];
	pixel32 color = MAP_LIGHT;

	switch (item->state)
	{
	case STEAM_BROWSE_INSTALLED:
		menu_community_installed_draw(box, card);
		return;
	case STEAM_BROWSE_UPDATE:
		snprintf(text, sizeof(text), "Update");
		color = MAP_YELLOW;
		break;
	case STEAM_BROWSE_QUEUED:
		snprintf(text, sizeof(text), "Queued");
		color = 0xFFFFFFFF;
		break;
	case STEAM_BROWSE_DOWNLOADING:
		if (status->size)
			snprintf(text, sizeof(text), "%d%%", percent(status));
		else
			snprintf(text, sizeof(text), "Starting");
		color = 0xFFFFFFFF;
		break;
	case STEAM_BROWSE_NO_FILES:
		snprintf(text, sizeof(text), "No files");
		break;
	default:
		size_words(item->size, text, sizeof(text));
		break;
	}
	mods_wide_text(text, wide, NUMBEROF(wide));
	menu_panel_label(&box, wide, FALSE, alignment, 0.94f, color);
}

static wchar_t const *item_kind(struct steam_browse_item const *item)
{
	return item->campaign && item->multiplayer ? L"Campaign, multiplayer" : item->campaign ? L"Campaign" :
		item->multiplayer ? L"Multiplayer" : L"Unknown";
}

static void byline(struct steam_browse_item const *item, wchar_t *author, short length)
{
	author[0] = 0;
	if (*item->author)
	{
		ustrcpy(author, L"by ");
		mods_wide_text(item->author, author + 3, length - 3);
	}
}

static void item_preview(struct steam_browse_item const *item, rectangle2d panel, rectangle2d const *join)
{
	static wchar_t const *const names[] = { L"Type", L"Subscribers", L"Updated", L"File size" };
	wchar_t title[96], author[104], description[600], subscribers[16], updated[24], size[24];
	wchar_t const *values[4];
	char text[32];
	short style;
	rectangle2d box = mods_preview_bounds(panel, &style);

	picture(item, box, style, join);
	mods_wide_text(item->title, title, NUMBEROF(title));
	mods_wide_text(item->description, description, NUMBEROF(description));
	byline(item, author, NUMBEROF(author));
	mods_preview_text(panel, style, title, author, *description ? description : L"Steam Workshop item", FALSE);
	snprintf(text, sizeof(text), "%lu", item->subscriptions);
	mods_wide_text(text, subscribers, NUMBEROF(subscribers));
	date_words(item->updated, text, sizeof(text));
	mods_wide_text(text, updated, NUMBEROF(updated));
	size_words(item->size, text, sizeof(text));
	mods_wide_text(text, size, NUMBEROF(size));
	values[0] = item_kind(item);
	values[1] = subscribers;
	values[2] = updated;
	values[3] = size;
	mods_panel_facts(panel, names, values);
}

static void item_card(struct steam_browse_item const *item, rectangle2d box, boolean selected)
{
	short x = box.x0, y = box.y0, style;
	wchar_t name[96], title[128], text[600];
	wchar_t const *rest;
	boolean paragraph;
	rectangle2d part = mods_card_picture_bounds(box, &style);

	picture(item, part, style, NULL);
	mods_wide_text(item ? item->title : "Loading...", name, NUMBEROF(name));
	rest = selection_line(name, title, TRUE, 138, 0.98f, &paragraph);
	set_rectangle2d(&part, x + 10, y + 126, box.x1 - 9, y + 146);
	menu_panel_name(&part, title, MENU_PANEL_LEFT, 0.98f, MAP_BLUE, TRUE, selected);
	offset_rectangle2d(&part, 0, 19);
	menu_panel_name(&part, rest, MENU_PANEL_LEFT, 0.98f, MAP_BLUE, TRUE, selected);
	if (!item)
		return;
	offset_rectangle2d(&part, 0, 23);
	byline(item, text, 104);
	menu_panel_text(&part, text, FALSE, FALSE, 0.88f, MAP_LIGHT);
	part.y0 = y + 195;
	part.y1 = part.y0 + 16;
	mods_wide_text(item->description, text, NUMBEROF(text));
	mods_lines(part, text, 4, selected ? MAP_LIGHT : 0xFF58B8FF, FALSE);
	part.y0 = y + 270;
	part.y1 = part.y0 + 18;
	menu_panel_text(&part, item_kind(item), FALSE, FALSE, 0.9f, MAP_LIGHT);
	offset_rectangle2d(&part, 0, 19);
	state_text(item, part, TRUE);
}

static void item_row(struct steam_browse_item const *item, rectangle2d box, boolean strip, boolean selected)
{
	short x = box.x0, middle = (box.y0 + box.y1) / 2;
	wchar_t name[96], author[100];
	rectangle2d part;

	mods_wide_text(item ? item->title : "Loading...", name, NUMBEROF(name));
	author[0] = 0;
	if (item)
		mods_wide_text(item->author, author, NUMBEROF(author));
	if (strip)
	{
		boolean wrap = menu_panel_width(name, TRUE, 0.77f) > 189;
		wchar_t title[128];
		wchar_t const *rest = L"";
		boolean paragraph;
		short style;

		part = mods_row_picture_bounds(box, 94, &style);
		picture(item, part, style, NULL);
		set_rectangle2d(&part, x + 94, middle - 10, x + 283, middle + 10);
		if (*author)
			offset_rectangle2d(&part, 0, -9);
		if (wrap)
			rest = selection_line(name, title, TRUE, 189, 0.65f, &paragraph);
		if (*rest)
		{
			offset_rectangle2d(&part, 0, -6);
			menu_panel_name(&part, title, MENU_PANEL_LEFT, 0.65f, 0xFF58B8FF, FALSE, selected);
			offset_rectangle2d(&part, 0, 13);
			menu_panel_name(&part, rest, MENU_PANEL_LEFT, 0.65f, 0xFF58B8FF, FALSE, selected);
		}
		else
			menu_panel_name(&part, name, MENU_PANEL_LEFT, wrap ? 0.73f : 0.77f, 0xFF58B8FF, FALSE, selected);
		if (*author)
		{
			offset_rectangle2d(&part, 0, *rest ? 15 : 18);
			menu_panel_text(&part, author, FALSE, FALSE, 0.84f, MAP_LIGHT);
		}
	}
	else
	{
		set_rectangle2d(&part, x + 6, box.y0, x + 34, box.y1);
		menu_panel_text(&part, L"MCC", TRUE, TRUE, 0.5f, 0xFF89DFFF);
		set_rectangle2d(&part, x + 42, box.y0, x + 298, box.y1);
		menu_panel_name(&part, name, MENU_PANEL_CENTER, 0.93f, MAP_BLUE, TRUE, selected);
	}
	set_rectangle2d(&part, x + 304, box.y0, x + 364, box.y1);
	if (item)
		state_text(item, part, FALSE);
}

static void item_list(point2d offset)
{
	struct community_catalogue const *list = &workshop.list;
	short rows = menu_map_selection_rows();
	short first = community_first(list, rows);
	short count = MIN(rows, list->matches - first);
	rectangle2d panel = mods_box(387, 86, 640, 394, offset);
	rectangle2d arrows[2];
	short i;

	if (list->matches > rows)
		for (i = 0; i < 2; i++)
			note_choice(menu_community_arrow_draw(i, offset, &arrows[i]), offset, i ? NEXT_PAGE : PREVIOUS_PAGE);
	if (menu_xbox_selection())
		menu_selection_cards(list->chosen - first, offset, count, list->matches > rows ? arrows : NULL);
	else
		menu_panel_draw(&panel);
	for (i = 0; i < count; i++)
	{
		struct steam_browse_item const *item = steam_browse_item(first + i);
		boolean selected = first + i == list->chosen;
		rectangle2d box = menu_community_row_bounds(i, rows, offset);

		note_choice(box, offset, first + i);
		if (menu_xbox_selection())
		{
			item_card(item, box, selected);
			continue;
		}
		if (selected || rows == 5)
			menu_panel_draw(&box);
		if (selected)
		{
			menu_panel_join(&panel, box);
			if (item)
				item_preview(item, panel, &box);
		}
		item_row(item, box, rows == 5, selected);
	}
}

/* ---------- the footer, and a list with nothing in it */

static void status_words(char *text, short length, boolean cards)
{
	struct steam_browse_status const *status = steam_browse_status();
	char const *words = !status->signed_in ? status->connecting ? "Signing in..." : "Signed out" :
		status->loading ? "Loading..." : *status->error ? "Unavailable" :
		workshop.filter.installed ? "Installed" : "Steam Workshop";

	if (status->downloading)
	{
		char waiting[24] = "";

		if (status->waiting)
			snprintf(waiting, sizeof(waiting), cards ? " +%d" : ", %d queued", status->waiting);
		snprintf(text, length, "%s%d%%%s", cards ? "" : "Downloading ", percent(status), waiting);
	}
	else if (cards)
		snprintf(text, length, "%s", *workshop.filter.search ? workshop.filter.search : words);
	else
		snprintf(text, length, "%s", words);
	if (!cards)
	{
		size_t used = strlen(text);

		snprintf(text + used, length - used, "    %d / %d    %s", workshop.list.matches ? workshop.list.chosen + 1 : 0,
			workshop.list.matches, workshop.filter.search);
	}
}

static void footer(struct widget_instance *list, point2d offset, short port)
{
	struct steam_browse_item const *item = chosen_item();
	boolean cards = menu_xbox_selection();
	boolean filtered = workshop.filter.installed || workshop.filter.sort;
	boolean reset = !workshop.list.matches && !steam_browse_status()->loading;
	wchar_t const *labels[4];
	wchar_t text[110];
	char status[108];
	rectangle2d box;

	labels[0] = filtered ? L"FILTERS *" : L"FILTERS";
	labels[1] = *workshop.filter.search ? L"CLEAR" : L"SEARCH";
	labels[2] = reset ? L"RESET" : !item ? L"DOWNLOAD" : busy(item) ? L"PROGRESS" : installed(item) ? L"MANAGE" : L"DOWNLOAD";
	labels[3] = L"BACK";
	if (workshop.notice && system_milliseconds() - workshop.notice_at >= NOTICE_MILLISECONDS)
		workshop.notice = NULL;
	if (!workshop.notice)
	{
		status_words(status, sizeof(status), cards);
		mods_wide_text(status, text, NUMBEROF(text));
	}
	box = cards ? mods_box(360, 450, 467, 475, offset) : mods_box(0, 449, 520, 475, offset);
	menu_panel_text(&box, workshop.notice ? workshop.notice : text, FALSE, cards, 0.92f, MAP_LIGHT);
	menu_community_footer_draw(list, offset, port, labels, reset || item, item != NULL);
}

static void no_items(point2d offset, short port)
{
	struct steam_browse_status const *status = steam_browse_status();
	boolean filtered = workshop.filter.installed || workshop.filter.type || *workshop.filter.search;
	boolean waiting = status->loading || status->connecting;
	rectangle2d box = mods_box(35, 170, 605, 203, offset);
	wchar_t text[160];

	menu_panel_name(&box, !status->signed_in ? status->connecting ? L"Signing in to Steam..." : L"Signed out of Steam" :
		waiting ? L"Retrieving the Workshop..." : *status->error ? L"Steam Workshop unavailable" :
		workshop.filter.installed ? L"No Workshop items installed" : L"No items found",
		MENU_PANEL_CENTER, 1.0f, MAP_BLUE, FALSE, FALSE);
	box = mods_box(105, 203, 535, 219, offset);
	if (status->signed_in && *status->error)
	{
		mods_wide_text(status->error, text, NUMBEROF(text));
		mods_lines(box, text, 3, MAP_LIGHT, TRUE);
		offset_rectangle2d(&box, 0, 50);
		menu_panel_text(&box, L"Trying again in a moment.", FALSE, TRUE, 0.94f, MAP_LIGHT);
		return;
	}
	if (!status->signed_in && !status->connecting)
		menu_panel_text(&box, L"Go back to sign in.", FALSE, TRUE, 1.0f, MAP_LIGHT);
	if (waiting || !status->signed_in || !filtered)
		return;
	menu_panel_text(&box, L"Try other words or reset the filters.", FALSE, TRUE, 1.0f, MAP_LIGHT);
	box = mods_box(246, 260, 394, 285, offset);
	note_choice(box, offset, RESET_FILTERS);
	mods_panel_button(box, port, _gamepad_analog_button_a, L"RESET FILTERS", TRUE, TRUE);
}

/* ---------- dialogs */

static void option_row(point2d offset, short y, short option, wchar_t const *name, wchar_t const *value)
{
	rectangle2d box = mods_box(166, y, 474, y + 31, offset);
	boolean selected = mods_button_focus(box, workshop.option == option);

	note_choice(box, offset, option);
	if (selected)
		menu_panel_draw(&box);
	box.x0 += 10;
	menu_panel_text(&box, name, FALSE, FALSE, 0.94f, MAP_LIGHT);
	box.x0 += 82;
	box.x1 = offset.x + 449;
	menu_panel_name(&box, value, MENU_PANEL_RIGHT, 0.78f, MAP_BLUE, FALSE, selected);
	box.x0 = box.x1;
	box.x1 += 20;
	menu_panel_text(&box, L">", FALSE, TRUE, 1.0f, MAP_LIGHT);
}

static void filters_dialog(point2d offset, short port)
{
	static wchar_t const *const sorts[] = { L"Trending", L"Most subscribed", L"Newest", L"Top rated" };
	static wchar_t const *const actions[] = { L"RESET", L"OK", L"CANCEL" };
	static short const buttons[] = { _gamepad_analog_button_y, _gamepad_analog_button_x, _gamepad_analog_button_b };
	struct steam_browse_filter const *draft = &workshop.draft;
	rectangle2d note = mods_box(151, 248, 489, 280, offset);
	short i;

	option_row(offset, 166, SHOW, L"Show", draft->installed ? L"Installed" : L"All items");
	option_row(offset, 202, SORT, L"Sort by", sorts[draft->sort]);
	menu_panel_text(&note, draft->installed ? L"Installed items are listed by name." : *draft->search ?
		L"A search is listed by relevance." : L"The Halo 1 items of the Steam Workshop.", FALSE, TRUE, 0.90f, MAP_LIGHT);
	for (i = 0; i < 3; i++)
	{
		rectangle2d box = mods_box(166 + i * 105, 300, 264 + i * 105, 325, offset);

		note_choice(box, offset, DEFAULTS + i);
		mods_panel_button(box, port, buttons[i], actions[i], workshop.option == DEFAULTS + i, TRUE);
	}
}

static void buttons_draw(struct widget_instance *list, point2d offset, short port, short count,
	short const *buttons, wchar_t const *const *labels)
{
	static short const width = 116, gap = 6;
	short left = 320 - (count * width + (count - 1) * gap) / 2;
	short i;

	for (i = 0; i < count; i++)
	{
		rectangle2d box = mods_box(left + i * (width + gap), 313, left + i * (width + gap) + width, 338, offset);

		menu_community_action_draw(list, port, box, buttons[i], labels[i], !i, TRUE);
	}
}

static void progress(point2d offset)
{
	struct steam_browse_status const *status = steam_browse_status();
	boolean downloading = workshop.subject.state == STEAM_BROWSE_DOWNLOADING;
	rectangle2d box = mods_box(174, 228, 466, 236, offset);
	char done[24], total[24], speed[24], text[80];
	wchar_t wide[80];

	if (downloading && status->size)
	{
		/* (in KB: the bar's lengths are 32 bits) */
		menu_community_progress_draw(box, (unsigned long)(MIN(status->done, status->size) / 1024),
			(unsigned long)(status->size / 1024) + 1);
		size_words(status->done, done, sizeof(done));
		size_words(status->size, total, sizeof(total));
		snprintf(text, sizeof(text), "%s / %s", status->done ? done : "0 MB", total);
		box = mods_box(174, 241, 466, 262, offset);
		mods_wide_text(text, wide, NUMBEROF(wide));
		menu_panel_text(&box, wide, FALSE, FALSE, 0.94f, MAP_LIGHT);
		size_words(status->speed, speed, sizeof(speed));
		if (status->speed)
			snprintf(text, sizeof(text), "%s/s    %d%%", speed, percent(status));
		else
			snprintf(text, sizeof(text), "%d%%", percent(status));
		mods_wide_text(text, wide, NUMBEROF(wide));
		menu_panel_label(&box, wide, FALSE, MENU_PANEL_RIGHT, 0.94f, MAP_LIGHT);
	}
	else
	{
		if (workshop.subject.state == STEAM_BROWSE_QUEUED && status->downloading)
			snprintf(text, sizeof(text), "%d of %d in the download queue", workshop.subject.queued, status->waiting);
		else
			snprintf(text, sizeof(text), "Asking Steam for the files...");
		mods_wide_text(text, wide, NUMBEROF(wide));
		box = mods_box(158, 228, 482, 250, offset);
		menu_panel_text(&box, wide, FALSE, TRUE, 0.94f, MAP_LIGHT);
	}
	box = mods_box(158, 274, 482, 296, offset);
	menu_panel_text(&box, L"You can keep browsing while it downloads.", FALSE, TRUE, 0.92f, MAP_LIGHT);
}

static void item_dialog(struct widget_instance *list, short port, point2d offset)
{
	static short const three[] = { _gamepad_analog_button_a, _gamepad_analog_button_x, _gamepad_analog_button_b };
	static short const two[] = { _gamepad_analog_button_a, _gamepad_analog_button_b };
	static short const leave[] = { _gamepad_analog_button_b, _gamepad_analog_button_x };
	struct steam_browse_item const *item = &workshop.subject;
	wchar_t const *labels[3];
	wchar_t wide[256], author[104];
	char text[32];
	rectangle2d box = mods_box(158, 164, 482, 190, offset);

	mods_wide_text(item->title, wide, 96);
	menu_panel_name(&box, wide, MENU_PANEL_CENTER, 0.96f, MAP_BLUE, FALSE, FALSE);
	box = mods_box(158, 192, 482, 214, offset);
	byline(item, author, NUMBEROF(author));
	menu_panel_text(&box, *author ? author : L"Steam Workshop", FALSE, TRUE, 0.95f, MAP_LIGHT);
	if (workshop.dialog == PROGRESS)
	{
		progress(offset);
		labels[0] = L"BACK";
		labels[1] = L"CANCEL";
		buttons_draw(list, offset, port, 2, leave, labels);
		return;
	}
	box = mods_box(166, 226, 474, 242, offset);
	if (workshop.dialog == FAILED)
	{
		mods_wide_text(steam_browse_status()->message, wide, NUMBEROF(wide));
		mods_lines(box, *wide ? wide : L"The item could not be downloaded.", 5, MAP_LIGHT, TRUE);
	}
	else if (workshop.dialog == REMOVE)
		mods_lines(box, L"Remove this item's files from mcc_maps? You can download it again.", 3, MAP_LIGHT, TRUE);
	else
	{
		size_words(item->size, text, sizeof(text));
		mods_wide_text(text, wide, NUMBEROF(wide));
		menu_panel_text(&box, L"File size", FALSE, FALSE, 0.94f, MAP_LIGHT);
		menu_panel_label(&box, wide, FALSE, MENU_PANEL_RIGHT, 0.94f, 0xFFFFFFFF);
		offset_rectangle2d(&box, 0, 21);
		date_words(item->updated, text, sizeof(text));
		mods_wide_text(text, wide, NUMBEROF(wide));
		menu_panel_text(&box, L"Updated", FALSE, FALSE, 0.94f, MAP_LIGHT);
		menu_panel_label(&box, wide, FALSE, MENU_PANEL_RIGHT, 0.94f, 0xFFFFFFFF);
		box = mods_box(158, 279, 482, 300, offset);
		menu_panel_text(&box, item->state == STEAM_BROWSE_UPDATE ? L"An update is available." :
			item->state == STEAM_BROWSE_INSTALLED ? L"Installed" : item->state == STEAM_BROWSE_NO_FILES ?
			L"This item has no files to download." : L"It is installed in mcc_maps.", FALSE, TRUE, 0.92f, MAP_LIGHT);
	}
	if (workshop.dialog == MANAGE)
	{
		labels[0] = item->state == STEAM_BROWSE_UPDATE ? L"UPDATE" : L"REINSTALL";
		labels[1] = L"REMOVE";
		labels[2] = L"BACK";
		buttons_draw(list, offset, port, 3, three, labels);
	}
	else if (workshop.dialog == REMOVE || (workshop.dialog == DOWNLOAD && item->state != STEAM_BROWSE_NO_FILES))
	{
		labels[0] = workshop.dialog == REMOVE ? L"REMOVE" : L"DOWNLOAD";
		labels[1] = L"CANCEL";
		buttons_draw(list, offset, port, 2, two, labels);
	}
	else
	{
		labels[0] = L"BACK";
		buttons_draw(list, offset, port, 1, leave, labels);
	}
}

/* the dialog's item as it is now, and a download that has ended */
static void update_subject(void)
{
	struct steam_browse_status const *status = steam_browse_status();
	struct steam_browse_item const *item = chosen_item();

	if (item && item->id == workshop.subject.id)
		workshop.subject = *item;
	if (workshop.dialog != PROGRESS)
		return;
	if (!status->signed_in && !busy(&workshop.subject))
		dialog(FAILED);
}

/* a download or a removal that ended since the last frame, told of */
static void update_work(void)
{
	struct steam_browse_status const *status = steam_browse_status();
	static wchar_t told[110];

	if (workshop.finished != status->finished)
	{
		boolean shown = workshop.dialog == PROGRESS && workshop.subject.id == status->finished_id;

		workshop.finished = status->finished;
		if (status->finished_how > 0)
			notice(L"Installed");
		else if (!status->finished_how && !shown)
			notice(L"A download failed");
		if (shown)
			dialog(status->finished_how ? BROWSE : FAILED);
	}
	if (workshop.removing && !status->removing)
	{
		/* (why some of it could not be, as it was said) */
		mods_wide_text(status->message, told, NUMBEROF(told));
		notice(!strncmp(status->message, "Removed", 7) ? L"Removed" : told);
	}
	workshop.removing = status->removing != 0;
}

void menu_workshop_draw(struct widget_instance *list, point2d offset, short port)
{
	static wchar_t const *const titles[] = { L"", L"FILTERS", L"DETAILS", L"DOWNLOAD", L"MANAGE", L"DOWNLOADING",
		L"DOWNLOAD FAILED", L"REMOVE" };
	struct steam_browse_status const *status = steam_browse_status();
	short rows = menu_map_selection_rows();
	rectangle2d box;

	steam_browse_show(community_first(&workshop.list, rows), rows, workshop.list.chosen, rows == 3 || rows == 5);
	if (steam_downloads_poll())
		mcc_maps_rescan();
	workshop.list.matches = (short)status->count;
	if (status->count)
		workshop.list.chosen = (short)PIN(workshop.list.chosen, 0, status->count - 1);
	update_work();
	if (menu_workshop_dialog())
		update_subject();
	workshop.targets = 0;
	if (!menu_workshop_dialog())
	{
		if (workshop.list.matches)
			item_list(offset);
		else
			no_items(offset, port);
		footer(list, offset, port);
		return;
	}
	if (workshop.dialog == DETAILS)
	{
		box = mods_box(170, 86, 470, 394, offset);
		menu_panel_draw(&box);
		item_preview(&workshop.subject, box, NULL);
		box = mods_box(456, 415, 584, 440, offset);
		menu_community_action_draw(list, port, box, _gamepad_analog_button_b, L"BACK", TRUE, TRUE);
		return;
	}
	box = mods_box(122, 119, 518, 357, offset);
	menu_panel_draw(&box);
	box = mods_box(158, 131, 482, 159, offset);
	menu_panel_name(&box, workshop.dialog == PROGRESS && workshop.subject.state == STEAM_BROWSE_QUEUED &&
		status->downloading ? L"QUEUED" : titles[workshop.dialog], MENU_PANEL_CENTER, 0.95f, MAP_BLUE, FALSE, FALSE);
	if (workshop.dialog == FILTERS)
		filters_dialog(offset, port);
	else
		item_dialog(list, port, offset);
}
