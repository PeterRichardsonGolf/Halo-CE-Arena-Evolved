/*
MENU_WORKSHOP.H

The Steam Workshop on the Mods screen, as Community Maps is drawn there.
menu_community_maps.c passes it the screen's input while it is open.
*/

#ifndef MENU_WORKSHOP_H
#define MENU_WORKSHOP_H

#include "math/integer_math.h"

struct widget_instance;

void menu_workshop_open(void);
void menu_workshop_reset(void);
void menu_workshop_query(char const *text);
boolean menu_workshop_dialog(void);
short menu_workshop_category(void);
boolean menu_workshop_button(short button);
boolean menu_workshop_click(short x, short y);
boolean menu_workshop_scroll(short steps);
void menu_workshop_draw(struct widget_instance *list, point2d offset, short port);

#endif
