/*
MENU_MAP_SELECTION.H

The PC menus' selection lists and their previews.
*/

#ifndef MENU_MAP_SELECTION_H
#define MENU_MAP_SELECTION_H

#include "math/integer_math.h"

struct widget_instance;
struct mcc_map_browser;

enum { PLAYER_SELECTION_ROWS = 11, COLOR_COUNT = 18, XBOX_SELECTION_CARDS = 3 };

struct player_selection_view
{
	boolean profiles;
	short count, selected;
	wchar_t const *names[PLAYER_SELECTION_ROWS];
	short colors[PLAYER_SELECTION_ROWS];
	wchar_t const *controls[PLAYER_SELECTION_ROWS], *difficulty[PLAYER_SELECTION_ROWS], *level[PLAYER_SELECTION_ROWS];
};

short menu_player_selection_rows(void);
void menu_player_selection_bounds(short row, rectangle2d *bounds);
void menu_player_selection_draw(struct player_selection_view const *view, point2d offset);

short menu_map_selection_rows(void);
boolean menu_xbox_selection(void);
void menu_selection_arrow_bounds(boolean right, rectangle2d *bounds);
void menu_selection_cards(short selected, point2d offset, short count, rectangle2d const *arrows);
wchar_t const *selection_line(wchar_t const *text, wchar_t line[128], boolean title,
	short width, real scale, boolean *paragraph);
boolean menu_selection_header(char const *name, point2d offset);
void menu_map_selection_bounds(boolean single_header, boolean difficulty, short row, rectangle2d *bounds);
void menu_map_selection_tab(boolean gametype, boolean category, short tab, rectangle2d *bounds);
/* port: the map lists' format tabs (XBOX, CUSTOM EDITION, MCC, and our
YELO, FORGE and DAILY where they are allowed), or the gametype list's banks
(our CONTENT EVOLVED, FIREFIGHT and FORGE too); drawing and hit testing lay
the tabs out by them, the view's format_tab the one shown
(more than fit scroll with the one `selected`, an arrow at the side with
more; the bits of `disabled` are tabs shown greyed, which choose nothing:
YELO, until its maps are supported) */
#define MENU_MAP_SELECTION_FORMATS 8
void menu_map_selection_formats(boolean gametype, wchar_t const *const *labels, short count, short selected,
	unsigned long disabled);
boolean menu_map_selection_format_disabled(short tab);
short menu_map_selection_format_count(void);
boolean pc_menu_map_selection_active(struct widget_instance *screen);
boolean pc_menu_map_selection_button(struct widget_instance *screen, short button);
boolean pc_menu_map_selection_scroll(struct widget_instance *screen, short steps);
boolean pc_menu_map_selection_click(struct widget_instance *screen, short x, short y);
void pc_menu_map_selection_hit_bounds(struct widget_instance *widget, rectangle2d *bounds);
boolean pc_menu_map_selection_draw(struct widget_instance *widget, point2d offset);

struct widget_instance *pc_menu_gametype_editor_draw(struct widget_instance *list, point2d offset);
wchar_t const *ui_widget_port_editor_text(struct widget_instance *widget, short index);
void ui_widget_port_editor_target(struct widget_instance *widget, rectangle2d const *bounds);

struct map_selection_view
{
	boolean solo, campaign, hosting, gametype;
	boolean editor, locked;
	struct widget_instance *controls[10];
	wchar_t const *values[10];
	/* (port: a value its A sets, drawn without the spinners' arrows) */
	boolean value_buttons[10];
	short bank;
	short format, port, first, count, selected;
	/* port: the format tab shown (of menu_map_selection_formats'), and
	whether the category tabs are (a Forge session's New Game has them) */
	short format_tab;
	boolean categories;
	struct mcc_map_browser const *browser;
	wchar_t const *names[10];
	short pictures[10];
	wchar_t title[64];
	wchar_t description[512];
	wchar_t publisher[128];
	boolean finished[3];
};

void menu_map_difficulty_draw(short chosen, point2d offset);
void menu_map_difficulty_header(point2d offset);
void menu_map_selection_draw(struct map_selection_view const *view, point2d offset);
void menu_map_card_draw(struct map_selection_view const *view, short row, point2d offset);

#endif
