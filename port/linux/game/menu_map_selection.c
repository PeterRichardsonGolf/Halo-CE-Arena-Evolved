/*
MENU_MAP_SELECTION.C

The map and mission lists share their preview and the bounds used
for drawing and picking. The menu's list still owns the selection.
*/

#include "cseries.h"
#include "menu_map_selection.h"
#include "menu_map_vote.h"
#include "mcc_menu_preview.h"
#include "menu_button_glyphs.h"
#include "interface/ui_widget.h"
#include "game/game.h"
#include "../src/p2p.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "rasterizer/rasterizer.h"
#include "tag_files/tag_groups.h"
#include "text/text_group.h"
#include "text/unicode.h"

#include <string.h>

char const *config_string(char const *name);
unsigned long config_changes(void);

#define SELECTION_BLUE 0xFF2896FFUL

enum
{
	PREVIEW_TOP = 86,
	PREVIEW_BOTTOM = 480 - PREVIEW_TOP,
	FILMSTRIP_ROWS = 5
};

short menu_map_selection_rows(void)
{
	static unsigned long read_at;
	static short rows;
	unsigned long changes = config_changes();

	/* (drawing and hit testing ask for the layout for every row and tab) */
	if (!rows || read_at != changes)
	{
		rows = !strcmp(config_string("display.map_selection_layout"), "filmstrip") ? FILMSTRIP_ROWS : 10;
		read_at = changes;
	}
	return rows;
}

void menu_map_selection_bounds(boolean single_header, boolean difficulty, short row, rectangle2d *bounds)
{
	short count = menu_map_selection_rows();
	boolean strip = count == FILMSTRIP_ROWS;
	short first = single_header ? 104 : 128;
	short height = strip ? (single_header ? 53 : 49) : (single_header ? 28 : 26);
	short travel = PREVIEW_BOTTOM - first - height;
	short top = first + (row * travel + (count - 1) / 2) / (count - 1);

	if (difficulty)
	{
		set_rectangle2d(bounds, 51, 78 + 33 * row, 283, 110 + 33 * row);
		return;
	}
	set_rectangle2d(bounds, 20, top, strip ? 389 : 400, top + height);
}

/* port: the format tabs' words (menu_map_selection_formats), and their
places between the two glyphs (x0 to x1 from the middle; empty for those
scrolled away) */
enum
{
	TABS_LEFT = -144,
	TABS_RIGHT = 144,
	/* (room at either side for the arrow that says there are more) */
	TABS_ARROW = 12
};

static struct
{
	wchar_t const *labels[MENU_MAP_SELECTION_FORMATS];
	short count, first, shown;
	unsigned long disabled;
	short x0[MENU_MAP_SELECTION_FORMATS], x1[MENU_MAP_SELECTION_FORMATS];
} selection_formats = { { L"XBOX", L"CUSTOM EDITION", L"MCC" }, 3, 0, 3, 0,
	{ -144, -72, 72 }, { -72, 72, 144 } };

static short selection_tab_width(short tab)
{
	return (short)(menu_panel_width(selection_formats.labels[tab], TRUE, 0.75f) + 16);
}

/* how many tabs from the first fit in `room` (at least one) */
static short selection_tabs_fitting(short first, short room)
{
	short shown = 0, used = 0;

	while (first + shown < selection_formats.count)
	{
		short width = selection_tab_width((short)(first + shown));

		if (shown && used + width > room)
			break;
		used += width;
		shown++;
	}
	return shown;
}

void menu_map_selection_formats(wchar_t const *const *labels, short count, short selected, unsigned long disabled)
{
	short index, total = 0, left = TABS_LEFT, room = TABS_RIGHT - TABS_LEFT, used = 0;

	selection_formats.count = (short)(count < 1 ? 1 : count > MENU_MAP_SELECTION_FORMATS ?
		MENU_MAP_SELECTION_FORMATS : count);
	selection_formats.disabled = disabled;
	for (index = 0; index < selection_formats.count; index++)
	{
		selection_formats.labels[index] = labels[index];
		total += selection_tab_width(index);
	}
	selected = (short)PIN(selected, 0, selection_formats.count - 1);
	if (total <= room)
		selection_formats.first = 0;
	else
	{
		left += TABS_ARROW;
		room -= 2 * TABS_ARROW;
		/* (the window moves only as far as it must to show the one
		selected, and keeps as many tabs as fit at the end) */
		selection_formats.first = (short)PIN(selection_formats.first, 0, selection_formats.count - 1);
		if (selected < selection_formats.first)
			selection_formats.first = selected;
		while (selection_formats.first < selected &&
			selection_formats.first + selection_tabs_fitting(selection_formats.first, room) <= selected)
		{
			selection_formats.first++;
		}
		while (selection_formats.first > 0 &&
			selection_formats.first - 1 + selection_tabs_fitting((short)(selection_formats.first - 1), room) >=
				selection_formats.count)
		{
			selection_formats.first--;
		}
	}
	selection_formats.shown = selection_tabs_fitting(selection_formats.first, room);
	total = 0;
	for (index = 0; index < selection_formats.shown; index++)
		total += selection_tab_width((short)(selection_formats.first + index));
	for (index = 0; index < selection_formats.count; index++)
	{
		short place = (short)(index - selection_formats.first);

		selection_formats.x0[index] = selection_formats.x1[index] = 0;
		if (place < 0 || place >= selection_formats.shown)
			continue;
		/* (each as wide as its words, spread over the room) */
		selection_formats.x0[index] = (short)(left + used * room / MAX(total, 1));
		used += selection_tab_width(index);
		selection_formats.x1[index] = (short)(left + used * room / MAX(total, 1));
	}
}

short menu_map_selection_format_count(void)
{
	return selection_formats.count;
}

boolean menu_map_selection_format_disabled(short tab)
{
	return tab >= 0 && tab < selection_formats.count && (selection_formats.disabled & (1UL << tab)) != 0;
}

void menu_map_selection_tab(boolean gametype, boolean category, short tab, rectangle2d *bounds)
{
	static short const category_edges[] = { -175, -144, 0, 144, 175 };
	short middle = menu_map_selection_rows() == FILMSTRIP_ROWS ? 205 : 210;
	short y = category ? 99 : 75;
	short count = selection_formats.count;

	(void)gametype;
	if (category)
	{
		set_rectangle2d(bounds, middle + category_edges[tab + 1], y, middle + category_edges[tab + 2], y + 23);
		return;
	}
	/* (port: the glyphs either side, and between them the tabs as
	menu_map_selection_formats laid them out; one scrolled away is empty) */
	if (tab < 0 || tab >= count)
	{
		short edge = tab < 0 ? -175 : TABS_RIGHT;

		set_rectangle2d(bounds, middle + edge, y, middle + edge + 31, y + 23);
		return;
	}
	if (selection_formats.x1[tab] <= selection_formats.x0[tab])
	{
		set_rectangle2d(bounds, 0, 0, 0, 0);
		return;
	}
	set_rectangle2d(bounds, middle + selection_formats.x0[tab], y, middle + selection_formats.x1[tab], y + 23);
}

/* an arrow inside either glyph when tabs are scrolled away that side */
static void selection_tab_arrows(boolean gametype, point2d offset)
{
	short side;

	for (side = 0; side < 2; side++)
	{
		struct bitmap_data *arrow;
		rectangle2d glyph, icon, source;
		short x, y;

		if (side ? selection_formats.first + selection_formats.shown >= selection_formats.count :
			selection_formats.first <= 0)
		{
			continue;
		}
		arrow = menu_panel_bitmap(side ? "pc\\bitmaps\\arrow_sm_right" : "pc\\bitmaps\\arrow_sm_left", 0);
		menu_map_selection_tab(gametype, FALSE, side ? selection_formats.count : -1, &glyph);
		offset_rectangle2d(&glyph, offset.x, offset.y);
		x = side ? (short)(glyph.x0 - TABS_ARROW + 3) : (short)(glyph.x1 + 3);
		y = (glyph.y0 + glyph.y1) / 2;
		/* (the 16 by 16 arrow frame has transparent padding on the right and below) */
		set_rectangle2d(&source, 0, 0, 6, 11);
		set_rectangle2d(&icon, x, y - 6, x + 6, y + 5);
		if (arrow)
			draw_bitmap_in_rect(arrow, &icon, &source, NULL, 0xFFFFFFFF, NULL, TRUE);
	}
}

static void selection_tabs(struct map_selection_view const *view, point2d offset, boolean category)
{
	static wchar_t const *const categories[] = { L"CAMPAIGN", L"MULTIPLAYER" };
	/* (port: the gametype banks' words too: the glue's, as the formats') */
	wchar_t const *const *formats = selection_formats.labels;
	short count = category ? NUMBEROF(categories) : selection_formats.count;
	short selected = category ? !view->campaign : view->format_tab;
	short tab;

	for (tab = -1; tab <= count; tab++)
	{
		rectangle2d box;
		wchar_t const *label;
		pixel32 color = 0xFF7EBCF0;

		menu_map_selection_tab(view->gametype, category, tab, &box);
		offset_rectangle2d(&box, offset.x, offset.y);
		if (tab == -1 || tab == count)
		{
			short x = (box.x0 + box.x1) / 2, middle = (box.y0 + box.y1) / 2;

			set_rectangle2d(&box, x - 12, middle - 8, x + 12, middle + 8);
			menu_button_glyph_tab(category, tab == count, view->port, &box);
			continue;
		}
		/* (port: scrolled away) */
		if (box.x1 <= box.x0)
			continue;
		label = category ? categories[tab] : formats[tab];
		/* (port: shown, but chooses nothing: YELO) */
		if (!category && menu_map_selection_format_disabled(tab))
			color = 0xFF3D5670;
		else if (tab == selected)
		{
			struct bitmap_data *glow = menu_panel_bitmap("pc\\lobby\\highlight", 0);
			short middle = (box.x0 + box.x1) / 2;
			short radius = menu_panel_width(label, TRUE, 0.75f) / 2 + 9;
			rectangle2d light;

			set_rectangle2d(&light, middle - radius, box.y0 - 2, middle + radius, box.y1 + 2);
			if (glow)
				draw_bitmap_in_rect(glow, &light, NULL, NULL, 0xCF168AFF, NULL, TRUE);
			color = 0xFFEDFAFF;
		}
		else if (category && !view->hosting)
			color = 0xFF527290;
		menu_panel_label(&box, label, TRUE, MENU_PANEL_CENTER, 0.75f, color);
	}
	if (!category)
		selection_tab_arrows(view->gametype, offset);
}

static void selection_picture(struct map_selection_view const *view, short index, rectangle2d box,
	short style, rectangle2d const *join)
{
	struct bitmap_data *bitmap = NULL;
	rectangle2d source;
	short frame = view->pictures[index];

	if (view->gametype)
	{
		bitmap = menu_panel_bitmap("pc\\bitmaps\\game_type_grafix", frame);
		set_rectangle2d(&source, 0, 0, 140, 114);
	}
	else if (view->browser)
		bitmap = mcc_menu_preview_row(view->browser, frame, &source);
	else if (view->format == P2P_MAP_XBOX && view->campaign)
	{
		bitmap = menu_panel_bitmap("ui\\shell\\bitmaps\\sp_levels", frame);
		set_rectangle2d(&source, 0, 0, 140, 114);
	}
	else
		bitmap = menu_map_picture(frame, &source);
	if (bitmap)
		menu_panel_picture(bitmap, source, &box, style, join->y0, join->y1);
	else
		menu_map_thumbnail(NULL, &box, style, join->y0, join->y1);
	if (!view->solo && !view->gametype)
		menu_panel_map_glyph(box, view->format, SELECTION_BLUE, TRUE);
}

/* the stock strings wrap mid-word. Only the player count and vehicle support start paragraphs */
static wchar_t const *selection_line(wchar_t const *text, wchar_t line[128], boolean title,
	short width, real scale, boolean *paragraph)
{
	wchar_t const *next = text;
	short n = 0, last = 0;

	*paragraph = FALSE;
	while (*text)
	{
		short breaks = 0;

		while (*text && *text <= L' ')
		{
			if (*text == L'\r' || *text == L'\n')
			{
				breaks++;
				if (*text == L'\r' && text[1] == L'\n')
					text++;
			}
			text++;
		}
		if (!*text || (n && breaks > 1))
		{
			*paragraph = breaks > 1;
			break;
		}
		if (n && breaks && line[n - 1] == L'-')
		{
			if (*text >= L'a' && *text <= L'z')
				n--;
		}
		else if (n && n < 124)
			line[n++] = L' ';
		while (*text > L' ' && n < 124)
			line[n++] = *text++;
		line[n] = 0;
		if (last && (n >= 124 || menu_panel_width(line, title, scale) > width))
		{
			line[last] = 0;
			return next;
		}
		if (n >= 124)
			break;
		last = n;
		next = text;
	}
	line[n] = 0;
	return text;
}

static short selection_lines(rectangle2d box, wchar_t const *text, boolean title, short limit,
	real scale, short height)
{
	wchar_t line[128];
	pixel32 color = title ? SELECTION_BLUE : 0xFFBDDFFF;

	while (*text && limit > 0 && box.y0 + height <= box.y1)
	{
		rectangle2d bounds = box;
		boolean paragraph;

		text = selection_line(text, line, title, box.x1 - box.x0, scale, &paragraph);
		if (*text && (limit == 1 || box.y0 + height * 2 + (paragraph ? 7 : 0) > box.y1))
		{
			short length = (short)ustrlen(line);

			line[length] = line[length + 1] = line[length + 2] = L'.';
			line[length + 3] = 0;
		}
		bounds.y1 = box.y0 + height;
		menu_panel_text(&bounds, line, title, TRUE, scale, color);
		box.y0 += height;
		if (paragraph)
		{
			box.y0 += 7;
			color = 0xFF57B9FF;
		}
		limit--;
	}
	return box.y0;
}

static void selection_details(struct map_selection_view const *view, rectangle2d panel, boolean inset)
{
	rectangle2d text, icon;
	short i, badges = 0, x;

	for (i = 0; i < NUMBEROF(view->finished); i++)
		if (view->finished[i])
			badges++;
	set_rectangle2d(&text, panel.x0 + 10, panel.y0 + (inset ? 142 : 133), panel.x1 - 10, panel.y1 - 7);
	text.y0 = selection_lines(text, view->title, TRUE, 2, 0.96f, 20) + 12;
	if (view->gametype)
	{
		text.x0 += 6;
		text.x1 -= 6;
		text.y0 += 3;
		selection_lines(text, view->description, FALSE, 7, 0.90f, 20);
		return;
	}
	if (badges)
		text.y1 -= 33;
	if (*view->publisher)
	{
		rectangle2d author = text;

		author.y0 = text.y1 - 17;
		text.y1 -= 21;
		menu_panel_text(&author, view->publisher, FALSE, TRUE, 0.88f, 0xFFBDDFFF);
	}
	selection_lines(text, view->description, FALSE, 7, 0.96f, 18);
	x = (panel.x0 + panel.x1) / 2 - badges * 17;
	for (i = 0; i < NUMBEROF(view->finished); i++)
	{
		struct bitmap_data *bitmap;

		if (!view->finished[i])
			continue;
		bitmap = menu_panel_bitmap("ui\\shell\\main_menu\\difficulty_select\\difficulty_options_small", i + 1);
		set_rectangle2d(&icon, x + 3, panel.y1 - 39, x + 31, panel.y1 - 8);
		if (bitmap)
			draw_bitmap_in_rect(bitmap, &icon, NULL, NULL, 0xFFFFFFFF, NULL, TRUE);
		x += 34;
	}
}

void menu_map_difficulty_header(point2d offset)
{
	struct bitmap_data *header = menu_panel_bitmap("pc\\main_menu\\difficulty_select\\header_choose_difficulty", 0);
	rectangle2d box, source;

	set_rectangle2d(&box, 35, 11, 640, 70);
	offset_rectangle2d(&box, offset.x, offset.y);
	set_rectangle2d(&source, 0, 0, 605, 59);
	if (header)
		draw_bitmap_in_rect(header, &box, &source, NULL, 0xFFFFFFFF, NULL, FALSE);
}

/* the solo menu's frames and text positions without its saved-game and campaign handlers */
void menu_map_difficulty_draw(short chosen, point2d offset)
{
	struct bitmap_data *bitmap = menu_panel_bitmap("pc\\bitmaps\\list_field", 0);
	long names = tag_loaded('ustr', "pc\\main_menu\\difficulty_select\\difficulty_options");
	long descriptions = tag_loaded('ustr', "pc\\main_menu\\difficulty_select\\difficulty_descriptions");
	rectangle2d box, source;
	short row;

	if (chosen < 0 || chosen >= NUMBER_OF_GAME_DIFFICULTY_LEVELS)
		return;
	set_rectangle2d(&box, 275, 78, 595, 400);
	offset_rectangle2d(&box, offset.x, offset.y);
	set_rectangle2d(&source, 0, 0, 320, 322);
	if (bitmap)
		ui_widget_port_draw_panel_section(bitmap, &box, &source);
	bitmap = menu_panel_bitmap("ui\\shell\\main_menu\\difficulty_select\\difficulty_options", chosen);
	set_rectangle2d(&box, 333, 88, 533, 299);
	offset_rectangle2d(&box, offset.x, offset.y);
	set_rectangle2d(&source, 0, 0, 200, 211);
	if (bitmap)
		draw_bitmap_in_rect(bitmap, &box, &source, NULL, 0xFFFFFFFF, NULL, TRUE);
	set_rectangle2d(&box, 287, 298, 580, 400);
	offset_rectangle2d(&box, offset.x, offset.y);
	if (descriptions != NONE)
		menu_panel_paragraph(&box, unicode_string_list_get_string(descriptions, chosen), SELECTION_BLUE);
	for (row = 0; row < NUMBER_OF_GAME_DIFFICULTY_LEVELS; row++)
	{
		boolean selected = row == chosen;

		menu_map_selection_bounds(FALSE, TRUE, row, &box);
		offset_rectangle2d(&box, offset.x, offset.y);
		if (selected)
		{
			bitmap = menu_panel_bitmap(row ? "pc\\bitmaps\\list_item_bkd" : "pc\\bitmaps\\list_item_bkd_top", 1);
			set_rectangle2d(&source, 0, 0, 232, 32);
			if (bitmap)
				ui_widget_port_draw_panel_section(bitmap, &box, &source);
		}
		box.x0 += 13;
		box.y0 += 5;
		if (names != NONE)
			menu_panel_paragraph(&box, unicode_string_list_get_string(names, row), selected ? 0xFFCCCCCC : 0xFF0080FF);
	}
}

static void editor_option(struct map_selection_view const *view, short row, rectangle2d text,
	boolean strip, pixel32 color)
{
	rectangle2d value = text, target = text;
	short side;

	if (strip)
	{
		text.y1 = value.y0 = (text.y0 + text.y1) / 2;
		text.y0 += 3;
		value.y1 -= 3;
	}
	else
	{
		target.x0 = value.x0 = text.x0 + 184;
		text.x1 = value.x0 - 6;
	}
	menu_panel_label(&text, view->names[row], TRUE, strip ? MENU_PANEL_CENTER : MENU_PANEL_LEFT, 0.79f, color);
	ui_widget_port_editor_target(view->controls[row], &target);
	for (side = 0; side < 2; side++)
	{
		struct bitmap_data *arrow = menu_panel_bitmap(side ? "pc\\bitmaps\\arrow_sm_right" : "pc\\bitmaps\\arrow_sm_left", 0);
		short x = side ? value.x1 - 10 : value.x0;
		short y = (value.y0 + value.y1) / 2;
		rectangle2d icon, source;

		/* (the 16 by 16 arrow frame has transparent padding on the right and below) */
		set_rectangle2d(&source, 0, 0, 6, 11);
		if (strip)
			set_rectangle2d(&icon, x, y - 6, x + 10, y + 6);
		else
			set_rectangle2d(&icon, x, y - 4, x + 4, y + 4);
		if (arrow)
			draw_bitmap_in_rect(arrow, &icon, strip ? NULL : &source, NULL, 0xFFFFFFFF, NULL, TRUE);
	}
	value.x0 += 14;
	value.x1 -= 14;
	menu_panel_text(&value, view->values[row], FALSE, TRUE, 0.90f, 0xFFBDDFFF);
}

void menu_map_selection_draw(struct map_selection_view const *view, point2d offset)
{
	short rows = menu_map_selection_rows();
	boolean strip = rows == FILMSTRIP_ROWS;
	boolean inset = !strip && menu_original_thumbnails();
	rectangle2d panel, join = { 0 }, picture;
	short row;

	if (!view->editor)
		selection_tabs(view, offset, FALSE);
	if (view->categories && !view->gametype)
		selection_tabs(view, offset, TRUE);
	set_rectangle2d(&panel, 400, PREVIEW_TOP, 620, PREVIEW_BOTTOM);
	offset_rectangle2d(&panel, offset.x, offset.y);
	menu_panel_draw(&panel);
	for (row = 0; row < view->count; row++)
	{
		rectangle2d box, text;
		boolean selected = row == view->selected;
		pixel32 color = selected ? 0xFF31A2FF : SELECTION_BLUE;

		if (view->editor)
		{
			short gap = strip ? 10 : 3;
			short pitch = PREVIEW_BOTTOM - PREVIEW_TOP + gap;

			set_rectangle2d(&box, 20, PREVIEW_TOP + row * pitch / rows, strip ? 389 : 400,
				PREVIEW_TOP + (row + 1) * pitch / rows - gap);
		}
		else
			menu_map_selection_bounds(!view->categories || view->gametype, FALSE, row, &box);
		offset_rectangle2d(&box, offset.x, offset.y);
		text = box;
		if (strip || selected)
		{
			/* (leave room for the join even on the name-only list) */
			box.x1 = panel.x0 - 11;
			menu_panel_draw(&box);
			if (selected)
			{
				join = box;
				menu_panel_join(&panel, join);
			}
		}
		if (strip)
		{
			rectangle2d gap = { 0 };
			short width = view->gametype ? 65 : 101;

			set_rectangle2d(&picture, box.x0 + 2, box.y0 + 2, box.x0 + width, box.y1 - 2);
			selection_picture(view, row, picture, MENU_THUMBNAIL_ROW, &gap);
			text.x0 += width + 5;
			text.x1 -= 9;
			color = selected ? 0xFFFFFFFF : 0xFF58B8FF;
		}
		else
		{
			text.x0 += 12;
			text.x1 -= 12;
		}
		if (view->values[row])
			editor_option(view, row, text, strip, color);
		else
		{
			if (view->editor)
				ui_widget_port_editor_target(view->controls[row], &box);
			menu_panel_text(&text, view->names[row], TRUE, !strip, strip ? 0.82f : 0.95f, color);
		}
	}
	if (view->selected != NONE)
	{
		if (inset)
			set_rectangle2d(&picture, panel.x0 + 40, panel.y0 + 17, panel.x1 - 40, panel.y0 + 131);
		else
			set_rectangle2d(&picture, panel.x0 + 2, panel.y0 + 2, panel.x1 - 2, panel.y0 + 178);
		selection_picture(view, view->selected, picture, inset ? MENU_THUMBNAIL_BORDERED : MENU_THUMBNAIL_PREVIEW, &join);
	}
	if (view->locked)
	{
		struct bitmap_data *lock = menu_panel_bitmap("pc\\bitmaps\\locked_gametype", 0);

		set_rectangle2d(&picture, panel.x0 + 9, panel.y0 + 9, panel.x0 + 25, panel.y0 + 25);
		if (lock)
			draw_bitmap_in_rect(lock, &picture, NULL, NULL, 0xFFFFFFFF, NULL, TRUE);
	}
	selection_details(view, panel, inset);
}
