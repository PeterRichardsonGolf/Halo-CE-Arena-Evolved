/*
AE_MENU_UPSTREAM_HOOKS.C

Content Evolved's PC menus give ui_widget.c hooks for their map selection,
gametype editor, lobby and server browser screens (menu_map_selection.c and
its menu_functions.c). Arena Evolved's menu_functions.c draws those screens
itself, so each hook here answers "not mine": ui_widget.c then does what it
did before them.
*/

#include "cseries.h"
#include "interface/ui_widget.h"
#include "menu_map_selection.h"
#include "menu_map_vote.h"
#include "menu_mods.h"
#include "menu_community_maps.h"
#include "menu_button_glyphs.h"

boolean pc_menu_map_selection_active(struct widget_instance *screen)
{
	(void)screen;
	return FALSE;
}

boolean pc_menu_map_selection_button(struct widget_instance *screen, short button)
{
	(void)screen; (void)button;
	return FALSE;
}

boolean pc_menu_map_selection_scroll(struct widget_instance *screen, short steps)
{
	(void)screen; (void)steps;
	return FALSE;
}

boolean pc_menu_map_selection_click(struct widget_instance *screen, short x, short y)
{
	(void)screen; (void)x; (void)y;
	return FALSE;
}

void pc_menu_map_selection_hit_bounds(struct widget_instance *widget, rectangle2d *bounds)
{
	(void)widget; (void)bounds;
}

boolean pc_menu_map_selection_draw(struct widget_instance *widget, point2d offset)
{
	(void)widget; (void)offset;
	return FALSE;
}

struct widget_instance *pc_menu_gametype_editor_draw(struct widget_instance *list, point2d offset)
{
	(void)list; (void)offset;
	return NULL;
}

unsigned char pc_menu_join_update(struct widget_instance *screen)
{
	(void)screen;
	return FALSE;
}

unsigned char pc_menu_browser_star_click(struct widget_instance *widget, short x)
{
	(void)widget; (void)x;
	return FALSE;
}

unsigned char pc_menu_lobby_scroll(struct widget_instance *screen, short x, short y, short steps)
{
	(void)screen; (void)x; (void)y; (void)steps;
	return FALSE;
}

unsigned char pc_menu_map_vote_scroll(struct widget_instance *widget, long steps)
{
	(void)widget; (void)steps;
	return FALSE;
}

/* Content Evolved's PC menus' panels and Xbox-style controller prompts (its menu_functions.c, menu_map_vote.c and
menu_map_selection.c), which its menu_button_glyphs.c draws the post-game and error prompts with: Arena Evolved's
menus draw their own, so these draw nothing and handle nothing */
boolean menu_xbox_selection(void)
{
	return FALSE;
}

boolean pc_menu_controller_button(struct widget_instance *screen, short button, short port, boolean physical,
	boolean *deleted)
{
	(void)screen; (void)button; (void)port; (void)physical; (void)deleted;
	return FALSE;
}

boolean menu_controller_caption(rectangle2d bounds, short button, short port, wchar_t const *caption,
	boolean focused, real alpha)
{
	(void)bounds; (void)button; (void)port; (void)caption; (void)focused; (void)alpha;
	return FALSE;
}

struct bitmap_data *menu_panel_bitmap(char const *name, short frame)
{
	(void)name; (void)frame;
	return NULL;
}

void menu_panel_draw(rectangle2d const *bounds)
{
	(void)bounds;
}

short menu_panel_width(wchar_t const *text, boolean large, real scale)
{
	(void)text; (void)large; (void)scale;
	return 0;
}

short menu_panel_text(rectangle2d const *bounds, wchar_t const *text, boolean large, boolean centered,
	real scale, pixel32 color)
{
	(void)bounds; (void)text; (void)large; (void)centered; (void)scale; (void)color;
	return 0;
}

void menu_panel_label(rectangle2d const *bounds, wchar_t const *text, boolean large, short alignment,
	real scale, pixel32 color)
{
	(void)bounds; (void)text; (void)large; (void)alignment; (void)scale; (void)color;
}

void menu_panel_name(rectangle2d const *bounds, wchar_t const *text, short alignment,
	real scale, pixel32 color, boolean align_capitals, boolean selected)
{
	(void)bounds; (void)text; (void)alignment; (void)scale; (void)color; (void)align_capitals; (void)selected;
}

/* Content Evolved's Installed Mods, Community Maps and Workshop tabs (its menu_mods.c and menu_community_maps.c, not
linked: Arena Evolved's mod list, map archive and Steam pages are its own) are never the screen shown */
boolean pc_menu_mods_active(struct widget_instance *screen)
{
	(void)screen;
	return FALSE;
}

boolean pc_menu_mods_buttons(struct widget_instance *screen)
{
	(void)screen;
	return FALSE;
}

boolean menu_mods_community(void)
{
	return FALSE;
}

boolean menu_mods_details(void)
{
	return FALSE;
}

boolean menu_mods_button(short button)
{
	(void)button;
	return FALSE;
}

void menu_mods_hover(short x, short y)
{
	(void)x; (void)y;
}

void menu_mods_stick(short x, short y)
{
	(void)x; (void)y;
}

boolean menu_community_dialog(void)
{
	return FALSE;
}
