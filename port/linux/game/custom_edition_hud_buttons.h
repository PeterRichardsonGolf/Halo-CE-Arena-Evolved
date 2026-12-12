/*
CUSTOM_EDITION_HUD_BUTTONS.H

hud_hires_tags.c's two calls into Content Evolved's Custom Edition cache (the controller sprites of a Custom Edition map's resource sheet),
answered for a build that has no such cache loaded (ae_ce152_glue.c): no sprites to forget, none to draw.
*/

#ifndef CUSTOM_EDITION_HUD_BUTTONS_H
#define CUSTOM_EDITION_HUD_BUTTONS_H

#include "interface/hud_draw.h"

static void ce_hud_buttons_forget(void)
{
}

static boolean ce_hud_button_draw(struct icon_hud_element_definition const *icon, rectangle2d *cursor, pixel32 color)
{
	(void)icon;
	(void)cursor;
	(void)color;
	return FALSE;
}

#endif
