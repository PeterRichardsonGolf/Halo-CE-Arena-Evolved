/*
AE_CROSSHAIR_DEBUG.C

The first time each reticle piece is drawn at a new size, one log line says
what sized it: the weapon and its HUD tag, the bitmap and its pixels, the
item's placement scale, the split screen scale, the bitmap group's flags and
HUD scales (Halo PC high resolution, MCC), the player's RETICLE SIZE, the field
of view and display.reticle_scale multiples, and the width and height it
covered on the screen (before those last two multiples). A piece drawn far too
big shows which of them made it so. The last 64 pieces logged are remembered;
a piece drawn at the same size again logs nothing.
*/

#include "cseries.h"
#include "items/weapons.h"
#include "tag_files/tag_files.h"
#include "bitmaps/bitmap_group.h"
#include "interface/hud_draw.h"

#include "ae_crosshair.h"
#include "ae_crosshair_debug.h"
#include "custom_edition_hud_scale.h"
#include "mcc_hud_draw.h"
#include "view_fov.h"

void platform_log(char const *format, ...);

#define AE_CROSSHAIR_DEBUG_SEEN 64

static struct
{
	long hud_index;
	long bitmap_group_index;
	short crosshair_index;
	short item_index;
	short bitmap_index;
	short width;
	short height;
} seen[AE_CROSSHAIR_DEBUG_SEEN];
static int seen_count;

void ae_crosshair_debug_begin(void)
{
	hud_draw_extent_begin();
}

void ae_crosshair_debug_note(short local_player_index, long weapon_index, long hud_index,
	short crosshair_index, short item_index, short state_index, long bitmap_group_index,
	short bitmap_index, short bitmap_width, short bitmap_height, int sprite,
	real placement_scale_x, real placement_scale_y, real scale)
{
	real_rectangle2d extent;
	short width;
	short height;
	int i;

	if (!hud_draw_extent_end(&extent))
		return;
	width = (short)(extent.x1 - extent.x0);
	height = (short)(extent.y1 - extent.y0);
	for (i = 0; i < seen_count; i++)
	{
		if (seen[i].hud_index == hud_index && seen[i].bitmap_group_index == bitmap_group_index &&
			seen[i].crosshair_index == crosshair_index && seen[i].item_index == item_index &&
			seen[i].bitmap_index == bitmap_index && seen[i].width == width && seen[i].height == height)
		{
			return;
		}
	}
	if (seen_count == AE_CROSSHAIR_DEBUG_SEEN)
		seen_count = 0;
	seen[seen_count].hud_index = hud_index;
	seen[seen_count].bitmap_group_index = bitmap_group_index;
	seen[seen_count].crosshair_index = crosshair_index;
	seen[seen_count].item_index = item_index;
	seen[seen_count].bitmap_index = bitmap_index;
	seen[seen_count].width = width;
	seen[seen_count].height = height;
	seen_count++;
	platform_log("crosshair size: %s, hud '%s' crosshair %d item %d (state %d), bitmap '%s' (flags 0x%x) #%d %dx%d%s, "
		"placement %.3f x %.3f, scale %.2f, group scale %.3f, pc scale %.3f, mcc scale %.3f, reticle size %.2f, "
		"fov %.2f, reticle_scale %.2f: %dx%d on the screen (local player %d)",
		weapon_index == NONE ? "no weapon" : tag_get_name(weapon_get(weapon_index)->definition_index),
		hud_index == NONE ? "none" : tag_get_name(hud_index), (int)crosshair_index, (int)item_index, (int)state_index,
		bitmap_group_index == NONE ? "none" : tag_get_name(bitmap_group_index),
		bitmap_group_index == NONE ? 0u : (unsigned)bitmap_group_get(bitmap_group_index)->flags, (int)bitmap_index,
		(int)bitmap_width, (int)bitmap_height, sprite ? " (a sprite)" : "",
		(double)placement_scale_x, (double)placement_scale_y, (double)scale,
		(double)(bitmap_group_index == NONE ? 1.0f : hud_bitmap_group_scale(bitmap_group_index)),
		(double)(bitmap_group_index == NONE ? 1.0f : custom_edition_hud_bitmap_scale(bitmap_group_index)),
		(double)(bitmap_group_index == NONE ? 1.0f : mcc_hud_bitmap_scale(bitmap_group_index)),
		(double)ae_crosshair_stock_size(local_player_index),
		(double)render_fov_reticle_scale(local_player_index), (double)render_reticle_scale(local_player_index),
		(int)width, (int)height, (int)local_player_index);
}
