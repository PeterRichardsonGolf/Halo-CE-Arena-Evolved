/*
HUD.H

header included in hcex build.
*/

#ifndef __HUD_H
#define __HUD_H
#pragma once

#include "math/integer_math.h"	/* (port: rectangle2d, hud_nav_point_placement's) */

/* ---------- constants */

/* ---------- macros */

/* ---------- structures */

#ifndef HALO_64BIT
struct hud_globals_definition;
#endif
struct tag_block;
union real_argb_color;
union real_point3d;

struct hud_scripted_globals_definition
{
	boolean show_hud;
	boolean show_hud_help_text;
	byte pad[2];
};

/* ---------- prototypes/HUD.C */

void hud_initialize(
	void);
void hud_dispose(
	void);
void hud_dispose_from_old_map(
	void);
boolean scripted_show_hud(
	boolean show);
boolean scripted_show_hud_help_text(
	boolean show);
void hud_update(
	void);
void hud_initialize_for_new_map(
	void);
void hud_initialize_nav_points(
	void);
void hud_initialize_nav_points_for_new_map(
	void);
void hud_dispose_nav_points_from_old_map(
	void);
void hud_dispose_nav_points(
	void);
void hud_activate_team_nav_point_with_flag(
	short nav_index,
	short team_index,
	short flag_index,
	float vertical_offset);
void hud_activate_team_nav_point_with_object(
	short nav_index,
	short team_index,
	long object_index,
	float vertical_offset);
void hud_deactivate_team_nav_point_with_flag(
	short team_index,
	short flag_index);
void hud_deactivate_team_nav_point_with_object(
	short team_index,
	long object_index);
void hud_unit_activate_nav_point_with_flag(
	short nav_index,
	long unit_index,
	short flag_index,
	float vertical_offset);
void hud_unit_activate_nav_point_with_object(
	short nav_index,
	long unit_index,
	long object_index,
	float vertical_offset);
void hud_unit_deactivate_nav_point_with_flag(
	long unit_index,
	short flag_index);
void hud_unit_deactivate_nav_point_with_object(
	long unit_index,
	long object_index);
void hud_update_nav_points(
	void);

wchar_t const *hud_get_item_string(
	long string_index);

void hud_load(
	boolean load);
void hud_autosave(
	boolean active);

void hud_picked_up_powerup(
	short local_player_index,
	long powerup_definition_index);
void hud_picked_up_grenade(
	short local_player_index,
	long grenade_definition_index);
void hud_picked_up_ammunition(
	short local_player_index,
	long weapon_definition_index,
	short ammunition_count);
void hud_picked_up_weapon(
	short local_player_index,
	long weapon_definition_index);
void hud_render_nav_points(
	short local_player_index);
void hud_draw_screen(
	void);

/* ---------- prototypes/HUD_NAV_POINTS.C */

#ifdef HALO_GAME_BROWSER
boolean hud_nav_point_color(
	char const *name,
	unsigned long *color);
#endif
short find_nav_point(
	char const *name);
/* port: find_nav_point's search, NONE with no error */
short hud_nav_point_index(
	char const *name);
short hud_get_nav_point_render_type(
	short local_player_index,
	union real_point3d const *head,
	union real_point3d const *position,
	long reference_object_index);
/* port: the debug settings the HUD's tests read, cached (hud_nav_points.c) */
enum hud_debug_flag
{
	_hud_debug_waypoint_log = 0,	/* debug.waypoint_log */
	_hud_debug_los_test_blink,	/* debug.los_test_blink */
	NUMBER_OF_HUD_DEBUG_FLAGS
};
boolean hud_debug_flag(
	short flag);
/* port: LINE OF SIGHT's test (the power items' waypoints, the objective's
nav points): nothing between the head and the position, the viewer's unit
and the vehicle it is in seen through, a hit on the reference object (or
the vehicle it is in) counting as seen */
boolean hud_nav_point_in_sight_of_unit(
	long unit_index,
	union real_point3d const *head,
	union real_point3d const *position,
	long reference_object_index);
boolean hud_nav_point_in_sight(
	short local_player_index,
	union real_point3d const *head,
	union real_point3d const *position,
	long reference_object_index);
void custom_render_nav_point(
	short local_player_index,
	union real_point3d const *position,
	short nav_index,
	short waypoint_type);
extern real hud_nav_point_ae_fade; /* AE hook */
/* port: where custom_render_nav_point_placed drew its arrow (size: its scale, 1 for the game's own) */
struct hud_nav_point_placement
{
	boolean drawn;
	boolean off_screen;	/* at the view's edge, pointing to it */
	boolean number;	/* the distance drawn by it, at number_bounds */
	short half_width;	/* half the arrow's drawn size, across (turned at the edge: its largest) */
	short half_height;	/* and up and down */
	short x;	/* its middle, in the view's coordinates */
	short y;
	rectangle2d number_bounds;	/* (the view's coordinates) */
};
void custom_render_nav_point_placed(
	short local_player_index,
	union real_point3d const *position,
	short nav_index,
	short waypoint_type,
	real size,
	boolean distance_shown,	/* (FALSE: the arrow alone, no distance by it) */
	struct hud_nav_point_placement *placement);
/* port: goals can suppress edge arrows and supply a fallback for a
missing sprite in the current view */
void hud_render_nav_point(
	short local_player_index,
	union real_point3d const *position,
	short nav_index,
	short waypoint_type,
	boolean in_view_only,
	char const *fallback_name);

/* ---------- prototypes/HUD_SOUNDS.C */

void hud_play_sound(
	short local_player_index,
	unsigned long state_flags,
	struct tag_block const *sounds,
	long *sound_indices,
	word *played_flags,
	short maximum_sound_count); /* port: what sound_indices holds */

/* port: a player's name's colour above their head: an ally's, or an
enemy's (hud.c) */
void hud_player_name_color(
	boolean ally,
	union real_argb_color *color);

/* ---------- globals */

extern struct hud_globals_definition *hud_globals;
extern struct hud_scripted_globals_definition *hud_scripted_globals;

/* ---------- public code */

#endif // __HUD_H
