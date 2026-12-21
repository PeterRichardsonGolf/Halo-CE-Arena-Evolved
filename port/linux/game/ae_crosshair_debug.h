#ifndef __AE_CROSSHAIR_DEBUG_H
#define __AE_CROSSHAIR_DEBUG_H
#pragma once

/*
AE_CROSSHAIR_DEBUG.H

A log line for each reticle piece's size the first time it is drawn
(ae_crosshair_debug.c).
*/

void ae_crosshair_debug_begin(void);
void ae_crosshair_debug_note(short local_player_index, long weapon_index, long hud_index,
	short crosshair_index, short item_index, short state_index, long bitmap_group_index,
	short bitmap_index, short bitmap_width, short bitmap_height, int sprite,
	real placement_scale_x, real placement_scale_y, real scale);

#endif
