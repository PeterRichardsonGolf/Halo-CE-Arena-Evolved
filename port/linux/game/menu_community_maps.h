/*
MENU_COMMUNITY_MAPS.H

The second tab of the PC Mods menu.
*/

#ifndef MENU_COMMUNITY_MAPS_H
#define MENU_COMMUNITY_MAPS_H

#include "math/integer_math.h"

struct widget_instance;

void menu_community_open(void);
void menu_community_reset(void);
void menu_community_query(char const *text);
boolean menu_community_dialog(void);
short menu_community_category(void);
boolean menu_community_button(short button);
boolean menu_community_click(short x, short y);
boolean menu_community_scroll(short steps);
void menu_community_join_draw(struct widget_instance *widget, point2d offset, short port);
void menu_community_draw(struct widget_instance *list, point2d offset, short port);

/* ---------- shared with the Steam Workshop's browser (menu_workshop.c) */

void menu_community_search_open(char const *query);
void menu_community_installed_draw(rectangle2d box, boolean card);
rectangle2d menu_community_row_bounds(short row, short rows, point2d offset);
rectangle2d menu_community_arrow_draw(boolean right, point2d offset, rectangle2d *arrow);
void menu_community_action_draw(struct widget_instance *list, short port, rectangle2d box, short button,
	wchar_t const *label, boolean focused, boolean enabled);
void menu_community_footer_draw(struct widget_instance *list, point2d offset, short port,
	wchar_t const *const labels[4], boolean choosable, boolean details);
void menu_community_progress_draw(rectangle2d box, unsigned long received, unsigned long total);

#endif
