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

/* Content Evolved's mod_bitmaps.c (a map's tags\...\name.hires.png HUD pictures and flag team textures) is not built
in Arena Evolved (#if 0 there): no mod picture is ever found */
long mod_bitmaps_hires_file_at(unsigned long address)
{
	(void)address;
	return NONE;
}

boolean mod_bitmaps_have_flag_teams(long tag_index)
{
	(void)tag_index;
	return FALSE;
}
