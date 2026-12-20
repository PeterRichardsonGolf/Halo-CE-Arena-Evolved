/*
HUD_DRAW.C

symbols in this file:
000C08E0 0010:
	_get_return_eip (0000)
000C08F0 0030:
	_check_stack_buffer (0000)
000C0920 0110:
	_code_000c0920 (0000)
000C0A30 0010:
	_hud_globals_get_scale (0000)
000C0A40 01f0:
	_hud_retrieve_bitmap_and_bounding_rect (0000)
000C0C30 01e0:
	_code_000c0c30 (0000)
000C0E10 01e0:
	_code_000c0e10 (0000)
000C0FF0 0038:
	_fast_ftol_C (0000)
000C1030 0140:
	_real_argb_color_to_pixel32 (0000)
000C1170 00c0:
	_real_rgb_color_to_pixel32 (0000)
000C1230 00b0:
	_real_alpha_intensity_to_pixel32 (0000)
000C12E0 03c0:
	_hud_calculate_point (0000)
000C16A0 0020:
	_get_flash_duration (0000)
000C16C0 0260:
	_get_flash_color (0000)
000C1920 0220:
	_code_000c1920 (0000)
000C1B40 08e0:
	_code_000c1b40 (0000)
000C2420 0180:
	_code_000c2420 (0000)
000C25A0 0140:
	_hud_draw_bitmap_direct (0000)
000C26E0 0520:
	_hud_draw_meter (0000)
000C2C00 0740:
	_hud_draw_numbers (0000)
000C3340 0040:
	_hud_draw_bitmap (0000)
000C3380 0280:
	_hud_draw_static_element (0000)
000C3600 0210:
	_hud_draw_weapon_overlays (0000)
0026FD68 0015:
	??_C@_0BF@LPAPHBIL@corrupt?5stack?5at?5?$CFd?$CB?$AA@ (0000)
0026FD80 0018:
	??_C@_0BI@PIKMLAKB@corrupt?5return?5address?$CB?$AA@ (0000)
0026FD98 0024:
	??_C@_0CE@JPFFJICF@c?3?2halo?2SOURCE?2interface?2hud_dra@ (0000)
0026FDBC 0011:
	??_C@_0BB@HJJFJKIM@frame_index?5?$DO?$DN?50?$AA@ (0000)
0026FDD0 0005:
	??_C@_04POIGMEJN@clip?$AA@ (0000)
0026FDD8 0036:
	??_C@_0DG@HKMKFIHC@player?9?$DOlocal_player_index?$DN?$DNrend@ (0000)
0026FE10 0011:
	??_C@_0BB@NLHGFKHK@verify?5?$DN?$DN?5result?$AA@ (0000)
0026FE24 0023:
	??_C@_0CD@KHKIMBNF@intensity?$DO?$DN0?40f?5?$CG?$CG?5intensity?$DM?$DN1?4@ (0000)
0026FE48 000a:
	??_C@_09MKANOGAA@placement?$AA@ (0000)
0026FE54 0013:
	??_C@_0BD@GFIGJECD@absolute_placement?$AA@ (0000)
0026FE68 002e:
	??_C@_0CO@FKHKBGNC@render?4local_player_index?$DN?$DNlocal@ (0000)
0026FE98 0004:
	__real@40c90e56 (0000)
0026FE9C 0025:
	??_C@_0CF@FIKNBIIH@dest_value?$DO?$DN0?40f?5?$CG?$CG?5dest_value?$DM?$DN@ (0000)
0026FEC4 001d:
	??_C@_0BN@IFLKFMOJ@source_bitmap?$DN?$DNnumber_bitmap?$AA@ (0000)
00453AB4 0004:
	_bss_00453ab4 (0000)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "passenger_camera.h" /* port: port/linux/game/passenger_camera.c */
#include "cseries/errors.h"
#include "math/real_math.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps_inlines.h"
#include "bitmaps/bitmap_utilities.h"
#include "cache/texture_cache.h"
#include "mcc_cache.h" /* port: port/linux/game/mcc_cache.h */
#include "mcc_hud_draw.h" /* port: port/linux/game/mcc_hud_draw.h */
#include "custom_edition_hud_scale.h" /* port: port/linux/game/custom_edition_hud_scale.c */
#include "effects/particles.h"
#include "game/game.h"
#include "game/players.h"
#include "interface/hud_definitions.h"
#include "interface/hud_draw.h"
#include "interface/interface.h"
#include "interface/unit_hud_interface_definition.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "objects/objects.h"
#include "rasterizer/rasterizer.h"
#include "render/render.h"
#include "units/unit_definitions.h"
#include "units/units.h"
#include "view_fov.h" /* port: port/linux/game/view_fov.c */
#include "ae_panels.h" /* AE hook */
#include "ae_hud_hires.h" /* AE hook */
#include "ae_pack_names.h" /* AE hook */
#include "ae_hud_offsets.h" /* AE hook */
#include "cache/cache_files.h" /* AE hook */
#include "ae_dev_hit_markers.h" /* AE hook */
#include "ae_crosshair.h" /* AE hook */
#include "ae_hud_safe_rules.h" /* AE hook */
#include "ae_split_layout.h" /* AE hook */
#include "ae_hud_style.h" /* AE hook */

/* ---------- constants */

enum
{
	_hud_dont_scale_offset_bit = 0,
	/* port: Halo PC's "use high resolution scale" (port/linux/game/ce_hud.c),
	which only a Custom Edition map's numbers keep: their digits are drawn
	at half size, as Halo PC draws them (no Xbox map sets it) */
	_hud_port_high_resolution_scale_bit = 2,
	/* (Content Evolved's name of it) */
	_hud_use_high_resolution_scale_bit = _hud_port_high_resolution_scale_bit,
};

/* hud number and meter definitions (no shared header declares these yet;
   number_hud_element_definition, hud_number_definition and
   rasterizer_meter_parameters have identical TU-local copies in hud_messaging.c,
   hud_nav_points.c, hud_weapon.c and rasterizer_xbox_dynavobgeom.c) */
enum
{
	hud_number_group_tag = 'hud#',
};

/* port: a bitmap group's flag for a bitmap addressed in texels */
enum
{
	_bitmap_linear_bit = 4,
};

enum hud_number_show_flags
{
	_hud_number_show_all_leading_zeros_bit = 0,
	_hud_number_show_only_when_zoomed_bit,
	_hud_number_show_trailing_m_bit,

	NUMBER_OF_HUD_NUMBER_SHOW_FLAGS
};

enum hud_number
{
	_hud_number_decimal_index = 10,
	_hud_number_colon_index,
	_hud_number_negative_sign_index,
	_hud_number_meters_index,
	_hud_number_kilometers_index
};

enum hud_meter_flags
{
	_hud_meter_switch_color_on_state_change_bit = 0,
	_hud_meter_interpolates_between_min_max_bit,
	_hud_meter_interpolate_in_hsv_space_bit,
	_hud_meter_interpolate_along_farthest_hue_path_bit,
	_hud_meter_invert_interpolation_value_bit,

	NUMBER_OF_HUD_METER_FLAGS
};

enum hud_flash_flags
{
	_hud_flash_reverse_colors_bit = 0,
};

enum hud_weapon_overlay_flags
{
	_hud_overlay_flashes_bit = 0,
	_hud_overlay_runtime_invalid_bit,
};

enum hud_multitexture_overlay_effector_type
{
	_hud_multitexture_overlay_effector_type_tint = 0,
	_hud_multitexture_overlay_effector_type_horizontal_offset,
	_hud_multitexture_overlay_effector_type_vertical_offset,
	_hud_multitexture_overlay_effector_type_alpha,

	NUMBER_OF_HUD_MULTITEXTURE_OVERLAY_EFFECTOR_TYPES
};

enum hud_multitexture_overlay_effector_destination
{
	_hud_multitexture_overlay_effector_destination_geometry_offset = 0,
	_hud_multitexture_overlay_effector_destination_primary_map,
	_hud_multitexture_overlay_effector_destination_secondary_map,
	_hud_multitexture_overlay_effector_destination_tertiary_map,

	NUMBER_OF_HUD_MULTITEXTURE_OVERLAY_EFFECTOR_DESTINATIONS
};

enum hud_multitexture_overlay_effector_source
{
	_hud_multitexture_overlay_effector_source_player_pitch = 0,
	_hud_multitexture_overlay_effector_source_player_pitch_tangent,
	_hud_multitexture_overlay_effector_source_player_yaw,
	_hud_multitexture_overlay_effector_source_weapon_ammo_loaded,
	_hud_multitexture_overlay_effector_source_weapon_ammo_total,
	_hud_multitexture_overlay_effector_source_weapon_heat,
	_hud_multitexture_overlay_effector_source_explicit,
	_hud_multitexture_overlay_effector_source_zoom_level,

	NUMBER_OF_HUD_MULTITEXTURE_OVERLAY_EFFECTOR_SOURCES
};

enum hud_multitexture_overlay_blend_function
{
	_hud_multitexture_overlay_blend_function_add = 0,
	_hud_multitexture_overlay_blend_function_subtract,
	_hud_multitexture_overlay_blend_function_multiply,
	_hud_multitexture_overlay_blend_function_multiply2x,
	_hud_multitexture_overlay_blend_function_dot,

	NUMBER_OF_HUD_MULTITEXTURE_OVERLAY_BLEND_FUNCTIONS
};

enum bitmap_group_type
{
	_bitmap_group_type_interface_bitmaps = 4,
};

enum
{
	_shader_framebuffer_blend_function_alpha_blend = 0,
	_shader_framebuffer_blend_function_multiply,
	_shader_framebuffer_blend_function_double_multiply,
	_shader_framebuffer_blend_function_add,
	_shader_framebuffer_blend_function_subtract,
	_shader_framebuffer_blend_function_component_min,
	_shader_framebuffer_blend_function_component_max,
	_shader_framebuffer_blend_function_alpha_multiply_add,
};

/* ---------- macros */

#define hud_number_definition_get(index) \
	((struct hud_number_definition *)tag_get(hud_number_group_tag, (index)))

#define _hud_anchor_right_bit 0
#define _hud_anchor_bottom_bit 1

/* ---------- structures */

struct number_hud_element_definition
{
	struct hud_placement_definition placement;
	struct hud_color_definition colors;
	char digits;
	byte number_flags;
	char fractional_digits;
	byte pad;
	long unused[3];
};

struct hud_number_definition
{
	struct tag_reference number_bitmap;
	char character_width;
	char screen_width;
	char x_offset;
	char y_offset;
	char decimal_point_width;
	char colon_width;
	short pad;
	long unused[19];
};

struct rasterizer_meter_parameters
{
	pixel32 gradient_min_color;
	pixel32 gradient_max_color;
	pixel32 background_color;
	pixel32 flash_color;
	boolean flash_color_is_negative;
	boolean tint_mode_2;
	byte pad12[2];
	pixel32 tint_color;
	real gradient;
};

struct weapon_hud_overlay_item
{
	struct hud_placement_definition placement;
	struct hud_color_definition colors;
	short frame_rate;
	short pad;
	short sequence_index;
	short type;
	long flags;
	long unused[14];
};

struct weapon_hud_overlay_definition
{
	struct tag_reference bitmap;
	struct tag_block items;
};

struct weapon_interface_magazine_state
{
	boolean reloading;
	boolean can_fire;
	short rounds_loaded;
	short rounds_loaded_maximum;
	short rounds_remaining;
	short rounds_remaining_maximum;
};

struct weapon_interface_state
{
	real heat;
	real age;
	boolean overheated;
	byte pad09;
	short magazine_count;
	struct weapon_interface_magazine_state magazines[2];
};

struct multitexture_overlay_hud_element_effector_definition
{
	long unused0[16];
	short destination_type;
	short destination;
	short source;
	word pad46;
	real in_bounds[2];
	real out_bounds[2];
	long unused58[16];
	real_rgb_color tint_color_lower_bounds;
	real_rgb_color tint_color_upper_bounds;
	short periodic_function;
	word padB2;
	real periodic_function_period;
	real periodic_function_phase;
	long unusedBC[8];
};

struct multitexture_overlay_hud_element_definition
{
	word flags;
	short type;
	short framebuffer_blend_function;
	word pad06;
	long unused08[8];
	word map_flags[3];
	short map_blending_function[2];
	short pad32;
	real_vector2d map_scale[3];
	real_vector2d map_offset[3];
	struct tag_reference map[3];
	short map_clamp[3];
	short pad9A;
	long unused9C[46];
	struct tag_block functions;
	long unused160[32];
};

typedef char number_hud_element_definition_size_assert[
	sizeof(struct number_hud_element_definition) == 0x54 ? 1 : -1];
typedef char hud_number_definition_size_assert[
	sizeof(struct hud_number_definition) == 0x64 ? 1 : -1];
typedef char rasterizer_meter_parameters_size_assert[
	sizeof(struct rasterizer_meter_parameters) == 0x1C ? 1 : -1];
typedef char weapon_interface_state_size_assert[
	sizeof(struct weapon_interface_state) == 0x20 ? 1 : -1];
typedef char multitexture_overlay_hud_element_effector_definition_size_assert[
	sizeof(struct multitexture_overlay_hud_element_effector_definition) == 0xDC ? 1 : -1];
typedef char multitexture_overlay_hud_element_definition_size_assert[
	sizeof(struct multitexture_overlay_hud_element_definition) == 0x1E0 ? 1 : -1];

/* ---------- prototypes */

static real_rectangle2d const *get_sprite_clip_rect(
	long bitmap_group_index,
	short sequence_index,
	short frame_index);
static void hud_calculate_bitmap_bounds(
	struct bitmap_data const *bitmap,
	short placement_type,
	real_rectangle2d const *clip,
	real_rectangle2d *bounds,
	boolean is_interface_bitmap);
static void hud_draw_bitmap_internal(
	void *meter_parameters,
	struct bitmap_data const *bitmap,
	point2d const *point,
	real_rectangle2d const *clip,
	real_rectangle2d const *bounds,
	real_vector2d const *xy_scale,
	real theta,
	pixel32 color,
	real reticle_scale);	/* port: (display.fov, display.reticle_scale, view_fov.c) */
static void hud_draw_bitmap_with_meter(
	void *meter_parameters,
	struct bitmap_data const *bitmap,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct hud_placement_definition const *placement,
	real_rectangle2d const *clip,
	real scale,
	real theta,
	pixel32 color,
	boolean in_multiplayer,
	boolean is_interface_bitmap,
	boolean is_crosshair_bitmap);
static boolean hud_draw_multitexture_overlay_get_current_weapon_definition(
	struct player_datum const *player,
	struct weapon_interface_state *weapon_state);
static void hud_draw_multitexture_overlay(
	struct multitexture_overlay_hud_element_definition const *overlay,
	short local_player_index,
	point2d const *point,
	real_rectangle2d const *clip,
	real_rectangle2d const *bounds,
	real_vector2d const *xy_scale,
	real theta,
	pixel32 color);

#ifdef _WIN64
/* <execinfo.h>'s (port/windows/src/win32_posix.c) */
int backtrace(void **frames, int count);
#endif

/* port_config.c's */
int config_boolean(const char *name);
const char *config_string(const char *name);
long config_integer(const char *name);
unsigned long config_changes(void);
unsigned long ae_config_player_changes(void); /* AE hook */

/* ---------- globals */

/* port: HUD AREA in the HUD's pass of a view (hud_area_begin): the view's
whole window */
static struct
{
	boolean active;
	rectangle2d window_bounds;
} hud_area_globals;
/* port: a hud bitmap's bad sequence or sprite was reported (once) */
static boolean hud_bad_bitmap_reported = FALSE;

/* ---------- public code */

/* Inspect the guarded caller's frame, not the return site of this helper.
 * A normal prologue would replace EBP and defeat the paired stack check. */
#ifndef HALO_XBOX_CONSOLE
__attribute__((noinline)) long get_return_eip(
	void)
{
#ifdef _WIN64
	/* an x64 Windows frame pointer points into its frame, not at the saved
	one, so there is no chain to follow: the unwind information finds the
	caller's return address instead (the return addresses into this
	function, into the guarded caller, and the guarded caller's own) */
	void *frames[3];

	return backtrace(frames, 3) == 3 ? (long)(__INTPTR_TYPE__)frames[2] : 0;
#else
	/* the caller's return address, as [ebp+4] is in the naked original */
	return (long)(__INTPTR_TYPE__)__builtin_return_address(1);
#endif
}
#else
__declspec(naked) long get_return_eip(
	void)
{
	__asm
	{
		mov eax, [ebp+4]
		ret
	}
}
#endif

real hud_globals_get_scale(
	boolean in_multiplayer)
{
	return 1.0f;
}

#ifndef HALO_CUSTOM_EDITION /* AE hook */
real hud_bitmap_group_scale(long bitmap_group_index) { (void)bitmap_group_index; return 1.0f; } /* AE hook: a build with no Custom Edition maps (the web's): their 1.0 */
#endif /* AE hook */
#ifdef HALO_CUSTOM_EDITION
/* port: the scale of what the HUD draws from a bitmap group with no
placement of its own to scale it (the HUD globals' digits, the waypoints'
arrows, the triangle over teammates: hud.c): a bitmap group forcing the high resolution scale is drawn at half
its size, and one with the 0.5 HUD scale at half that (the elements of HUD
interfaces have it from their placements: ce_hud.c) */
real hud_bitmap_group_scale(
	long bitmap_group_index)
{
	real scale = 1.0f;

	if (bitmap_group_index != NONE)
	{
		struct bitmap_group const *group = bitmap_group_get(bitmap_group_index);

		if (TEST_FLAG(group->flags, _bitmap_group_force_hud_high_resolution_scale_bit))
			scale *= 0.5f;
		if (TEST_FLAG(group->flags, _bitmap_group_half_hud_scale_bit))
			scale *= 0.5f;
	}
	return scale;
}

/* port: the weapon's zoom mask (interface.c) and its group's high
resolution scale. The screen effect draws a mask at its bitmap's size
(rasterizer_xbox_screen_effect.c), so a Custom Edition map's high resolution
mask is drawn at that scale, as Halo PC with Chimera draws it
(fix/hud_bitmap_scale.cpp); any other mask (a cinematic's) at its size */
static struct bitmap_data const *hud_screen_effect_mask;
static real hud_screen_effect_mask_bitmap_scale = 1.0f;

void hud_set_screen_effect_mask(
	struct bitmap_data const *mask,
	long bitmap_group_index)
{
	hud_screen_effect_mask = mask;
	hud_screen_effect_mask_bitmap_scale = mask ? hud_bitmap_group_scale(bitmap_group_index) : 1.0f;
}

real hud_screen_effect_mask_scale(
	struct bitmap_data const *mask)
{
	return mask && mask == hud_screen_effect_mask ? hud_screen_effect_mask_bitmap_scale : 1.0f;
}
#endif

void hud_retrieve_bitmap_and_bounding_rect(
	long bitmap_group_index,
	short sequence_index,
	short frame_index,
	struct bitmap_data const **bitmap,
	real_rectangle2d const **clip)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	match_assert("c:\\halo\\SOURCE\\interface\\hud_draw.c", 193, bitmap);
	match_assert("c:\\halo\\SOURCE\\interface\\hud_draw.c", 194, clip);

	if (bitmap_group_index!=NONE)
	{
		struct bitmap_group *group = bitmap_group_get(bitmap_group_index);

		/* port: and not below the first sequence (the index is the map's) */
		if (sequence_index>=0 && sequence_index<group->sequences.count)
		{
			struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
				&group->sequences, sequence_index, struct bitmap_group_sequence);
			long sprite_count;

			frame_index &= 0x7FFF;
			match_assert("c:\\halo\\SOURCE\\interface\\hud_draw.c", 205, frame_index >= 0);

			sprite_count = sequence->sprites.count;
			if (sprite_count)
			{
				/* port: a negative sprite count would give a negative sprite.
				A sprite's bitmap must be one the group has, or the sprite is
				not drawn. */
				struct bitmap_group_sprite *sprite = sprite_count>0 ? TAG_BLOCK_GET_ELEMENT(
					&sequence->sprites, frame_index%sprite_count, struct bitmap_group_sprite) : NULL;

				if (sprite && sprite->bitmap_index>=0 && sprite->bitmap_index<group->bitmaps.count)
				{
					*bitmap = TAG_BLOCK_GET_ELEMENT(
						&group->bitmaps, sprite->bitmap_index, struct bitmap_data);
				}
				else
				{
					*bitmap = NULL;
					if (!hud_bad_bitmap_reported)
					{
						hud_bad_bitmap_reported = TRUE;
						error(_error_silent, "hud bitmap 0x%08lX sequence #%d has a bad sprite (not drawn)",
							(unsigned long)bitmap_group_index, sequence_index);
					}
				}
			}
			else
			{
				*bitmap = bitmap_group_get_bitmap_from_sequence(
					bitmap_group_index, sequence_index, frame_index);
			}
		}
	}

	if (*bitmap)
		*clip = get_sprite_clip_rect(bitmap_group_index, sequence_index, frame_index);
	else
		*clip = NULL;

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 228);

	return;
}

static boolean hud_draw_multitexture_overlay_get_current_weapon_definition(
	struct player_datum const *player,
	struct weapon_interface_state *weapon_state)
{
	boolean result = FALSE;
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	long weapon_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	weapon_index = unit_inventory_get_weapon(
		player->unit_index,
		unit_get(player->unit_index)->unit.current_weapon_index);
	if (weapon_index == NONE)
	{
		struct unit_datum *unit = unit_get(player->unit_index);

		if (unit->object.parent_object_index != NONE &&
			unit->unit.parent_seat_index != NONE)
		{
			struct unit_datum *parent_unit = unit_get(unit->object.parent_object_index);
			struct unit_seat *seat = TAG_BLOCK_GET_ELEMENT(
				&unit_definition_get(parent_unit->definition_index)->unit.seats,
				unit->unit.parent_seat_index,
				struct unit_seat);

			if (TEST_FLAG(seat->flags, _unit_seat_gunner_bit))
			{
				weapon_index = unit_inventory_get_weapon(
					unit->object.parent_object_index,
					unit_get(
						unit->object.parent_object_index)->unit.current_weapon_index);
			}
		}
	}

	match_assert(
		"c:\\halo\\SOURCE\\interface\\hud_draw.c",
		1021,
		player->local_player_index==render.local_player_index);

	if (weapon_index != NONE)
	{
		struct weapon_definition *weapon_definition = weapon_definition_get(
			weapon_get(weapon_index)->definition_index);

		weapon_build_weapon_interface_state(weapon_index, weapon_state);
		result = TRUE;
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 1032);

	return result;
}

/* port: the Xbox point sampled the HUD's multitexture overlays and meters
for one player, whose HUD it drew texel for pixel at 640x480, and filtered
them for split screen, whose HUD it scaled. Drawn at any other size they are
scaled too, and point sampling gives them blocky, uneven edges (the most on a
Custom Edition map's HUD, whose high resolution bitmaps are drawn at half
their size): filtered then, as split screen's were.
display.resolution_scaling = "original" draws at 640x480, texel for pixel. */
static boolean hud_point_sampled(
	real_vector2d const *xy_scale)
{
	return local_player_count() == 1 &&
		halo_screen_scale() == 1.0f &&
		xy_scale->i == 1.0f &&
		xy_scale->j == 1.0f;
}

static void hud_draw_multitexture_overlay(
	struct multitexture_overlay_hud_element_definition const *overlay,
	short local_player_index,
	point2d const *point,
	real_rectangle2d const *clip,
	real_rectangle2d const *bounds,
	real_vector2d const *xy_scale,
	real theta,
	pixel32 color)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	struct player_datum *player;
	struct weapon_interface_state weapon_state;
	struct dynamic_screen_vertex vertices[4];
	struct rasterizer_dynamic_screen_geometry_parameters parameters;
	real_point2d texture_offset[3];
	real_rgb_color texture_tint[3];
	real texture_fade[3];
	real_vector2d geometry_offset;
	real sin_theta;
	real cos_theta;
	short vertex_index;
	short map_index;
	short function_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	sin_theta = (real)sin(theta);
	texture_offset[0].x = overlay->map_offset[0].i;
	texture_offset[0].y = overlay->map_offset[0].j;
	texture_offset[1].x = overlay->map_offset[1].i;
	texture_offset[1].y = overlay->map_offset[1].j;
	texture_offset[2].x = overlay->map_offset[2].i;
	texture_offset[2].y = overlay->map_offset[2].j;
	texture_tint[0].red = 0.0f;
	texture_tint[0].green = 0.0f;
	texture_tint[0].blue = 0.0f;
	texture_tint[1].red = 0.0f;
	texture_tint[1].green = 0.0f;
	texture_tint[1].blue = 0.0f;
	texture_tint[2].red = 0.0f;
	texture_tint[2].green = 0.0f;
	texture_tint[2].blue = 0.0f;
	texture_fade[0] = 1.0f;
	texture_fade[1] = 1.0f;
	texture_fade[2] = 1.0f;
	geometry_offset.i = 0.0f;
	geometry_offset.j = 0.0f;
	cos_theta = (real)cos(theta);

	player = player_get(local_player_get_player_index(local_player_index));
	hud_draw_multitexture_overlay_get_current_weapon_definition(
		player,
		&weapon_state);

	for (vertex_index = 0; vertex_index < 4; vertex_index++)
	{
		real texture_x = ((vertex_index + 1) & 2) ? clip->x1 : clip->x0;
		real texture_y = vertex_index > 1 ? clip->y1 : clip->y0;
		real bound_x = ((vertex_index + 1) & 2) ? bounds->x1 : bounds->x0;
		real bound_y = vertex_index > 1 ? bounds->y1 : bounds->y0;

		vertices[vertex_index].position.x = (real)(point->x + fast_ftol(
			(bound_x*cos_theta-bound_y*sin_theta)*xy_scale->i));
		vertices[vertex_index].position.y = (real)(point->y + fast_ftol(
			(bound_y*cos_theta+bound_x*sin_theta)*xy_scale->j));
		vertices[vertex_index].texture_coordinates.x = texture_x;
		vertices[vertex_index].texture_coordinates.y = texture_y;
		vertices[vertex_index].color = color;
	}

	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_texture_scale[0].i = 1.0f;
	parameters.map_scale[0].j = 1.0f;
	parameters.map_scale[0].i = 1.0f;
	parameters.meter_parameters = NULL;
	parameters.point_sampled = hud_point_sampled(xy_scale);
	parameters.map[0] = bitmap_group_get_bitmap_from_sequence(
		overlay->map[0].index,
		0,
		0);
	parameters.map[1] = bitmap_group_get_bitmap_from_sequence(
		overlay->map[1].index,
		0,
		0);
	parameters.map[2] = bitmap_group_get_bitmap_from_sequence(
		overlay->map[2].index,
		0,
		0);

	for (map_index = 0; map_index < 3; map_index++)
	{
		if (parameters.map[map_index])
		{
			real scale_x = overlay->map_scale[map_index].i == 0.0f ?
				1.0f : 1.0f/overlay->map_scale[map_index].i;
			real scale_y = overlay->map_scale[map_index].j == 0.0f ?
				1.0f : 1.0f/overlay->map_scale[map_index].j;
			boolean non_power_of_two =
				((parameters.map[map_index]->width-1)&parameters.map[map_index]->width) != 0 ||
				((parameters.map[map_index]->height-1)&parameters.map[map_index]->height) != 0;
			if (non_power_of_two)
			{
				parameters.map_texture_scale[map_index].i =
					1.0f/(real)parameters.map[map_index]->width;
				parameters.map_texture_scale[map_index].j =
					1.0f/(real)parameters.map[map_index]->height;
			}
			else
			{
				parameters.map_texture_scale[map_index].i = 1.0f;
				parameters.map_texture_scale[map_index].j = 1.0f;
			}

			parameters.map_offset[map_index] = &texture_offset[map_index];
			/* port: an MCC map's linear bitmaps are addressed in texels (its
			own: those copied in, Firefight's weapons', keep the Xbox's) */
			if (mcc_cache_tags_loaded() && mcc_cache_contains(parameters.map[map_index], sizeof(struct bitmap_data)))
			{
				boolean mcc_linear = TEST_FLAG(parameters.map[map_index]->flags, _bitmap_linear_bit);
				parameters.map_texture_scale[map_index].i = mcc_linear ? (real)parameters.map[map_index]->width : 1.0f;
				parameters.map_texture_scale[map_index].j = mcc_linear ? (real)parameters.map[map_index]->height : 1.0f;
			}
			parameters.map_scale[map_index].i = scale_x;
			parameters.map_scale[map_index].j = scale_y;
			parameters.map_wrapped[map_index] = (boolean)overlay->map_clamp[map_index];
		}

		if (map_index < 2)
		{
			short *out_modes[2] =
			{
				&parameters.map0_to_1_blend_function,
				&parameters.map1_to_2_blend_function
			};

			switch (overlay->map_blending_function[map_index])
			{
			case _hud_multitexture_overlay_blend_function_add:
				*out_modes[map_index] =
					_shader_framebuffer_blend_function_alpha_blend;
				break;

			case _hud_multitexture_overlay_blend_function_subtract:
				*out_modes[map_index] = (short)ae_hud_multitexture_subtract(CACHE_FILE_TAGS_ARE_CE(), _shader_framebuffer_blend_function_double_multiply, _shader_framebuffer_blend_function_multiply); /* AE hook */
				break;

			case _hud_multitexture_overlay_blend_function_multiply:
				*out_modes[map_index] =
					_shader_framebuffer_blend_function_multiply;
				break;

			case _hud_multitexture_overlay_blend_function_multiply2x:
				*out_modes[map_index] =
					_shader_framebuffer_blend_function_add;
				break;

			case _hud_multitexture_overlay_blend_function_dot:
				*out_modes[map_index] =
					_shader_framebuffer_blend_function_subtract;
				break;
			}
		}
		else
		{
			parameters.framebuffer_blend_function =
				overlay->framebuffer_blend_function;
		}
	}

	for (function_index = 0;
		function_index < overlay->functions.count;
		function_index++)
	{
		static real theta;
		struct multitexture_overlay_hud_element_effector_definition *effector;
		real source_value = 0.0f;
		real dest_value;
		real_rgb_color dest_color;

		theta += 0.05f;
		effector = TAG_BLOCK_GET_ELEMENT(
			&overlay->functions,
			function_index,
			struct multitexture_overlay_hud_element_effector_definition);

		switch (effector->source)
		{
		case _hud_multitexture_overlay_effector_source_player_pitch:
			{
				/* port: the scope's ticks follow the view. The unit's aim
				changes once a tick, so the ticks stepped across the picture. */
				real_euler_angles2d angles;

				euler_angles2d_from_vector3d(&angles, &render.camera.forward);
				source_value = angles.pitch;
			}
			break;

		case _hud_multitexture_overlay_effector_source_player_pitch_tangent:
		case _hud_multitexture_overlay_effector_source_player_yaw:
			source_value = 0.0f;
			break;

		case _hud_multitexture_overlay_effector_source_weapon_ammo_loaded:
			source_value = (real)weapon_state.magazines[0].rounds_loaded;
			break;

		case _hud_multitexture_overlay_effector_source_weapon_ammo_total:
			source_value = (real)weapon_state.magazines[0].rounds_remaining;
			break;

		case _hud_multitexture_overlay_effector_source_weapon_heat:
			source_value = weapon_state.heat;
			break;

		case _hud_multitexture_overlay_effector_source_explicit:
			source_value = effector->in_bounds[0];
			break;

		case _hud_multitexture_overlay_effector_source_zoom_level:
			source_value = (real)player_control_get_zoom_level(local_player_index);
			break;
		}

		if (effector->in_bounds[1] == effector->in_bounds[0] ||
			effector->out_bounds[1] == effector->out_bounds[0])
		{
			dest_value = effector->out_bounds[0];
			dest_color = effector->tint_color_lower_bounds;
		}
		else
		{
			real fraction = PIN(
				(source_value-effector->in_bounds[0])/
					(effector->in_bounds[1]-effector->in_bounds[0]),
				0.0f,
				1.0f);

			scalars_interpolate(
				effector->out_bounds[0],
				effector->out_bounds[1],
				fraction,
				&dest_value);
			rgb_colors_interpolate(
				&dest_color,
				0,
				&effector->tint_color_lower_bounds,
				&effector->tint_color_upper_bounds,
				fraction);
		}

		switch (effector->destination)
		{
		case _hud_multitexture_overlay_effector_destination_geometry_offset:
			geometry_offset.i =
				effector->destination_type ==
					_hud_multitexture_overlay_effector_type_horizontal_offset ?
				dest_value : 0.0f;
			geometry_offset.j =
				effector->destination_type ==
					_hud_multitexture_overlay_effector_type_vertical_offset ?
				dest_value : 0.0f;
			parameters.offset = &geometry_offset;
			break;

		case _hud_multitexture_overlay_effector_destination_primary_map:
			if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_tint)
			{
				texture_tint[0] = dest_color;
				parameters.map_tint[0] = &texture_tint[0];
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_horizontal_offset)
			{
				parameters.map_offset[0]->x += dest_value;
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_vertical_offset)
			{
				parameters.map_offset[0]->y += dest_value;
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_alpha)
			{
				texture_fade[0] = dest_value;
				parameters.map_fade[0] = &texture_fade[0];
				match_assert(
					"c:\\halo\\SOURCE\\interface\\hud_draw.c",
					1287,
					dest_value>=0.0f && dest_value<=1.0f);
			}
			break;

		case _hud_multitexture_overlay_effector_destination_secondary_map:
			if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_tint)
			{
				texture_tint[1] = dest_color;
				parameters.map_tint[1] = &texture_tint[1];
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_horizontal_offset)
			{
				parameters.map_offset[1]->x += dest_value;
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_vertical_offset)
			{
				parameters.map_offset[1]->y += dest_value;
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_alpha)
			{
				texture_fade[1] = dest_value;
				parameters.map_fade[1] = &texture_fade[1];
				match_assert(
					"c:\\halo\\SOURCE\\interface\\hud_draw.c",
					1310,
					dest_value>=0.0f && dest_value<=1.0f);
			}
			break;

		case _hud_multitexture_overlay_effector_destination_tertiary_map:
			if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_tint)
			{
				texture_tint[2] = dest_color;
				parameters.map_tint[2] = &texture_tint[2];
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_horizontal_offset)
			{
				parameters.map_offset[2]->x += dest_value;
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_vertical_offset)
			{
				parameters.map_offset[2]->y += dest_value;
			}
			else if (effector->destination_type ==
				_hud_multitexture_overlay_effector_type_alpha)
			{
				texture_fade[2] = dest_value;
				parameters.map_fade[2] = &texture_fade[2];
				match_assert(
					"c:\\halo\\SOURCE\\interface\\hud_draw.c",
					1333,
					dest_value>=0.0f && dest_value<=1.0f);
			}
			break;
		}
	}

	if (ae_panels_hiding_ce()) return; /* AE hook */
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 1372);

	return;
}

pixel32 real_alpha_intensity_to_pixel32(
	real alpha,
	real intensity)
{
	real_argb_color color;

	match_assert(
		"..\\bitmaps\\bitmaps_inlines.h",
		0x13F,
		alpha>=0.0f && alpha<=1.0f);
	match_assert(
		"..\\bitmaps\\bitmaps_inlines.h",
		0x140,
		intensity>=0.0f && intensity<=1.0f);

	color.alpha = alpha;
	color.red = intensity;
	color.green = intensity;
	color.blue = intensity;

	return real_argb_color_to_pixel32(&color);
}

void hud_calculate_point(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct hud_placement_definition const *placement,
	struct bitmap_data const *bitmap_data,
	boolean in_multiplayer,
	real override_scale,
	point2d *result)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	real_point2d point;
	real scale;
	short corner;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	if (in_multiplayer && override_scale != 0.0f)
	{
		scale = override_scale;
	}
	else
	{
		scale = hud_globals_get_scale(in_multiplayer);
	}

	match_assert(
		"c:\\halo\\SOURCE\\interface\\hud_draw.c",
		125,
		render.local_player_index==local_player_index);
	match_assert(
		"c:\\halo\\SOURCE\\interface\\hud_draw.c",
		126,
		absolute_placement);
	match_assert(
		"c:\\halo\\SOURCE\\interface\\hud_draw.c",
		127,
		placement);

	/* port: MCC edge-center anchors use the current player's viewport. */
	if (mcc_hud_anchor_point(absolute_placement->corner, placement, bitmap_data,
		scale, &render.camera.window_bounds, &render.camera.viewport_bounds, result))
		return;

	corner = absolute_placement->corner;
	if (corner < _hud_anchor_center)
	{
		point.x = placement->offset.x *
			(TEST_FLAG(corner, _hud_anchor_right_bit) ? -1 : 1) * scale +
			render.camera.window_bounds.v[
				((corner & FLAG(_hud_anchor_right_bit)) << 1) |
					FLAG(_hud_anchor_right_bit)] -
			render.camera.viewport_bounds.x0;
		point.y = placement->offset.y *
			(TEST_FLAG(corner, _hud_anchor_bottom_bit) ? -1 : 1) * scale +
			render.camera.window_bounds.v[corner & FLAG(_hud_anchor_bottom_bit)] -
			render.camera.viewport_bounds.y0;
	}
	else
	{
		point2d window_center;
		/* port: the view's middle, where its camera aims, with HUD AREA too
		(hud_area_window; in the zoomed layout, the same middle) */
		rectangle2d window;

		hud_area_window(&window);
		window_center.x = (short)((window.x1 + window.x0) / 2);
		window_center.y = (short)((window.y1 + window.y0) / 2);

		point.x = window_center.x - render.camera.viewport_bounds.x0 +
			placement->offset.x * scale;
		point.y = window_center.y - render.camera.viewport_bounds.y0 +
			placement->offset.y * scale;
	}

	if (bitmap_data)
	{
		switch (corner)
		{
		case _hud_anchor_top_left:
			point.x += bitmap_data->registration_point.x * scale;
			point.y += bitmap_data->registration_point.y * scale;
			break;

		case _hud_anchor_top_right:
			point.x += (bitmap_data->registration_point.x - bitmap_data->width) * scale;
			point.y += bitmap_data->registration_point.y * scale;
			break;

		case _hud_anchor_bottom_left:
			point.x += bitmap_data->registration_point.x * scale;
			point.y += (bitmap_data->registration_point.y - bitmap_data->height) * scale;
			break;

		case _hud_anchor_bottom_right:
			point.x += (bitmap_data->registration_point.x - bitmap_data->width) * scale;
			point.y += (bitmap_data->registration_point.y - bitmap_data->height) * scale;
			break;

		case _hud_anchor_center:
			point.x += (bitmap_data->registration_point.x + bitmap_data->width / 2) * scale;
			point.y += (bitmap_data->registration_point.y + bitmap_data->width / 2) * scale;
			break;

		default:
			match_assert(
				"c:\\halo\\SOURCE\\interface\\hud_draw.c",
				174,
				!"unreachable");
			break;
		}
	}

	result->x = (short)fast_ftol(point.x);
	result->y = (short)fast_ftol(point.y);

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 181);

	return;
}

long get_flash_duration(
	struct hud_color_definition const *hud_color)
{
	return fast_ftol(hud_color->flash_period * 30.0f);
}

pixel32 get_flash_color(
	struct hud_color_definition const *hud_color,
	long reference_value)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	real_argb_color result;
	real_argb_color base_color;
	real_argb_color flash_color;
	real flash_phase;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	/* port: the phase of the frame, not the tick
	(port/linux/game/render_interpolation.c) */
	flash_phase = (real)fmod(
		render_interpolation_ticks_since(game_time_get(), reference_value) * (1.0f / TICKS_PER_SECOND),
		hud_color->flash_period);
	pixel32_to_real_argb_color(hud_color->color, &base_color);
	pixel32_to_real_argb_color(hud_color->flash_color, &flash_color);

	if (flash_phase < hud_color->number_of_flashes *
		(hud_color->flash_delay + hud_color->flash_length))
	{
		flash_phase = (real)fmod(
			flash_phase,
			hud_color->flash_delay + hud_color->flash_length);

		if (!reference_value)
		{
			if (TEST_FLAG(
				hud_color->flash_flags,
				_hud_flash_reverse_colors_bit))
			{
				result = base_color;
			}
			else
			{
				result = flash_color;
			}
		}
		else if (flash_phase < hud_color->flash_length)
		{
			/* the color is blended as a vector of its first three components
			 * followed by a scalar for the fourth (n[3]) */
			real fraction = square_root(
				PIN(
					(real)(1.0 -
						(cos(flash_phase / hud_color->flash_length * 6.283f) + 1.0) * 0.5),
					0.0f,
					1.0f));

			if (TEST_FLAG(
				hud_color->flash_flags,
				_hud_flash_reverse_colors_bit))
			{
				vectors_interpolate(
					(real_vector3d const *)&flash_color,
					(real_vector3d const *)&base_color,
					fraction,
					(real_vector3d *)&result);
				scalars_interpolate(
					flash_color.n[3],
					base_color.n[3],
					fraction,
					&result.n[3]);
			}
			else
			{
				vectors_interpolate(
					(real_vector3d const *)&base_color,
					(real_vector3d const *)&flash_color,
					fraction,
					(real_vector3d *)&result);
				scalars_interpolate(
					base_color.n[3],
					flash_color.n[3],
					fraction,
					&result.n[3]);
			}
		}
		else
		{
			if (TEST_FLAG(
				hud_color->flash_flags,
				_hud_flash_reverse_colors_bit))
			{
				result = flash_color;
			}
			else
			{
				result = base_color;
			}
		}
	}
	else
	{
		result = base_color;
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 311);

	return real_argb_color_to_pixel32(&result);
}

void hud_draw_weapon_overlays(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct weapon_hud_overlay_definition const *overlays,
	long type_flags,
	long reference_time,
	short draw_flags,
	boolean in_multiplayer)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	long item_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	for (item_index = 0; item_index < overlays->items.count; item_index++)
	{
		struct weapon_hud_overlay_item const *item = TAG_BLOCK_GET_ELEMENT(
			&overlays->items,
			item_index,
			struct weapon_hud_overlay_item);

		if (!TEST_FLAG(item->flags, _hud_overlay_runtime_invalid_bit) &&
			(item->type & type_flags))
		{
			struct bitmap_group_sequence *sequence = NULL;
			pixel32 color;
			short frame_index;

			ae_hud_offsets_overlay_item(&item->placement); /* AE hook */
			if (ae_pack_names_overlay_item(absolute_placement, &item->placement, item_index, in_multiplayer)) continue; /* AE hook */

			/* port: the item's sequence is the map's. Only one the bitmap has
			is looked at, and a sequence with no sprites stays on frame 0
			(it was a divide by zero). The bad sequence itself isn't drawn
			(hud_retrieve_bitmap_and_bounding_rect). */
			if (overlays->bitmap.index!=NONE)
			{
				struct bitmap_group *group = bitmap_group_get(overlays->bitmap.index);

				if (item->sequence_index>=0 && item->sequence_index<group->sequences.count)
				{
					sequence = TAG_BLOCK_GET_ELEMENT(
						&group->sequences,
						item->sequence_index,
						struct bitmap_group_sequence);
				}
				else if (!hud_bad_bitmap_reported)
				{
					hud_bad_bitmap_reported = TRUE;
					error(_error_silent, "hud overlay bitmap 0x%08lX has no sequence #%d (not drawn)",
						(unsigned long)overlays->bitmap.index, item->sequence_index);
				}
			}

			if (TEST_FLAG(item->flags, _hud_overlay_flashes_bit) &&
				TEST_FLAG(draw_flags, _hud_draw_flashing_bit))
			{
				color = get_flash_color(&item->colors, reference_time);
			}
			else
			{
				color = item->colors.color;
			}

			if (TEST_FLAG(item->flags, _hud_overlay_flashes_bit) &&
				TEST_FLAG(draw_flags, _hud_draw_flashing_bit) &&
				item->frame_rate > 0 &&
				sequence && sequence->sprites.count > 0)
			{
				frame_index = (short)(((game_time_get() - reference_time) /
					item->frame_rate / TICKS_PER_SECOND) % sequence->sprites.count);
			}
			else
			{
				frame_index = 0;
			}

			{
				struct bitmap_data const *bitmap = NULL;
				real_rectangle2d const *clip = NULL;

				hud_retrieve_bitmap_and_bounding_rect(
					overlays->bitmap.index,
					item->sequence_index,
					frame_index,
					&bitmap,
					&clip);

				if (bitmap && _texture_cache_bitmap_get_hardware_format(
					(struct bitmap_data *)bitmap,
					FALSE,
					TRUE))
				{
					hud_draw_bitmap_with_meter(
						NULL,
						bitmap,
						absolute_placement,
						&item->placement,
						clip,
						1.0f,
						0.0f,
						color,
						in_multiplayer,
						FALSE,
						FALSE);
				}
			}
		}
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 748);

	return;
}

void hud_draw_bitmap(
	struct bitmap_data const *bitmap,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct hud_placement_definition const *placement,
	real_rectangle2d const *clip,
	real scale,
	real theta,
	pixel32 color,
	boolean in_multiplayer,
	boolean is_interface_bitmap,
	boolean is_crosshair_bitmap)
{
	hud_draw_bitmap_with_meter(
		NULL,
		bitmap,
		absolute_placement,
		placement,
		clip,
		scale,
		theta,
		color,
		in_multiplayer,
		is_interface_bitmap,
		is_crosshair_bitmap);

	return;
}

#ifndef HALO_XBOX_CONSOLE
/* port: a screen wider than 640 widens the HUD's window, which the HUD's
elements keep to by their corners (the ammo counter to the left edge). The
zoomed view's elements (the sniper rifle's angle ticks and range numbers)
are placed by a corner too, but where they meet the scope, which is at the
middle: drawn in a 640 wide window at the middle of the wide one, they meet
it again. An element is the zoomed view's when its overlays follow the zoom
level, or a number is shown only when zoomed. */
boolean hud_multitexture_overlays_follow_zoom(
	struct tag_block const *multitexture_overlays)
{
	long overlay_index;

	for (overlay_index = 0; overlay_index < multitexture_overlays->count; overlay_index++)
	{
		struct multitexture_overlay_hud_element_definition const *overlay = TAG_BLOCK_GET_ELEMENT(
			multitexture_overlays,
			overlay_index,
			struct multitexture_overlay_hud_element_definition);
		long effector_index;

		for (effector_index = 0; effector_index < overlay->functions.count; effector_index++)
		{
			struct multitexture_overlay_hud_element_effector_definition const *effector = TAG_BLOCK_GET_ELEMENT(
				&overlay->functions,
				effector_index,
				struct multitexture_overlay_hud_element_effector_definition);

			if (effector->source == _hud_multitexture_overlay_effector_source_zoom_level)
				return TRUE;
		}
	}
	return FALSE;
}

boolean hud_number_shows_only_when_zoomed(
	struct number_hud_element_definition const *number)
{
	return TEST_FLAG(number->number_flags, _hud_number_show_only_when_zoomed_bit);
}

/* the window as it would be 640 wide, at the middle of the wide one (each
split screen window its share). port: of the view's whole window, where
its camera aims, not HUD AREA's part of it (hud_area_begin) */
void hud_zoomed_layout_begin(
	rectangle2d *saved_window_bounds)
{
	rectangle2d whole;
	long width;
	short inset;

	hud_area_window(&whole);
	width = whole.x1 - whole.x0;
	inset = (short)((width - width * 640 / halo_screen_width()) / 2);
	*saved_window_bounds = render.camera.window_bounds;
	ae_panels_zoom_element(TRUE); /* AE hook */
	render.camera.window_bounds.x0 = (short)(whole.x0 + inset);
	render.camera.window_bounds.x1 = (short)(whole.x1 - inset);
}

/* port: HUD AREA (display.hud_area): "full", "16:9" or "4:3", as the
width of the HUD's part of the screen to its height (0 for all of it) */
static real hud_area_aspect(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static real aspect = 0.0f;

	/* (read again when Settings changes it) */
	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		char const *value = config_string("display.hud_area");

		read_at = ae_config_player_changes(); /* AE hook */
		if (!csstrcmp(value, "16:9"))
			aspect = 16.0f / 9.0f;
		else if (!csstrcmp(value, "4:3"))
			aspect = 4.0f / 3.0f;
		else
			aspect = 0.0f;
	}

	return aspect;
}

/* port: HUD SAFE AREA (display.hud_safe_area, 0 to 10 percent): the HUD's frame pulled in from the screen's edges
(ae_hud_safe_rules.h); only the window's edges that lie on the screen's, so a split screen's inner edges stay */
static void hud_safe_area_clip(
	rectangle2d *window_bounds)
{
	rectangle2d const *screen = &rasterizer_globals.reserved04.screen_bounds;
	int percent = ae_hud_safe_percent(config_integer("display.hud_safe_area")); /* AE hook */
	struct ae_safe_rect screen_rect, window_rect, result;

	if (percent == 0)
		return;
	screen_rect.x0 = screen->x0; screen_rect.y0 = screen->y0; screen_rect.x1 = screen->x1; screen_rect.y1 = screen->y1;
	window_rect.x0 = window_bounds->x0; window_rect.y0 = window_bounds->y0;
	window_rect.x1 = window_bounds->x1; window_rect.y1 = window_bounds->y1;
	result = ae_hud_safe_window(screen_rect, window_rect, percent); /* AE hook */
	window_bounds->x0 = (short)result.x0; window_bounds->y0 = (short)result.y0;
	window_bounds->x1 = (short)result.x1; window_bounds->y1 = (short)result.y1;
}

/* port: the HUD's pass of a view (interface_draw_screen) drawn in HUD
AREA's part of the screen: a screen of the area's shape, as tall as this
one, at its middle, and that screen's title-safe frame (the HUD's, as
rasterizer_xbox.c sets frame_bounds in proportion to the width). The
view's window (render.camera.window_bounds, which every HUD element's
corner, the messages, the scoreboard and the postgame's screens keep to) is
clipped to that frame: a view's sides at the screen's edges move in, those
where views meet stay. On a screen no wider than the area, nothing moves.
The view's camera was set up from the whole window before this, and what is
placed by the view's middle (the reticle, the zoomed view's elements) stays
there; only the HUD's sides move */
void hud_area_begin(
	rectangle2d *saved_window_bounds)
{
	rectangle2d const *screen = &rasterizer_globals.reserved04.screen_bounds;
	rectangle2d const *frame = &rasterizer_globals.reserved04.frame_bounds;
	real aspect = hud_area_aspect();
	real screen_width = (real)(screen->x1 - screen->x0);
	real area_width = (real)(screen->y1 - screen->y0) * aspect;

	*saved_window_bounds = render.camera.window_bounds;
	hud_area_globals.window_bounds = render.camera.window_bounds;
	hud_area_globals.active = TRUE;
	/* HUD SAFE AREA (display.hud_safe_area): the window's edges on the screen's edges pulled in, before HUD AREA's clip */
	hud_safe_area_clip(&render.camera.window_bounds);
	if (aspect > 0.0f && screen_width > 0.0f && area_width < screen_width)
	{
		/* (the area's side margin, and its frame's inset in proportion) */
		real margin = (screen_width - area_width) / 2.0f +
			(real)(frame->x0 - screen->x0) * area_width / screen_width;
		short x0 = (short)(screen->x0 + margin + 0.5f);
		short x1 = (short)(screen->x1 - margin + 0.5f);

		render.camera.window_bounds.x0 = MAX(render.camera.window_bounds.x0, x0);
		render.camera.window_bounds.x1 = MIN(render.camera.window_bounds.x1, x1);
		if (render.camera.window_bounds.x1 <= render.camera.window_bounds.x0)
			render.camera.window_bounds = hud_area_globals.window_bounds;
	}
}

void hud_area_end(
	rectangle2d const *saved_window_bounds)
{
	render.camera.window_bounds = *saved_window_bounds;
	hud_area_globals.active = FALSE;
}

/* port: the view's whole window (its camera's), in HUD AREA's pass as
outside it */
void hud_area_window(
	rectangle2d *window_bounds)
{
	*window_bounds = hud_area_globals.active ? hud_area_globals.window_bounds : render.camera.window_bounds;
}

/* port: how far HUD AREA has moved the view's HUD's left and right sides
in (0 for all of it, and outside the HUD's pass) */
void hud_area_insets(
	short *left,
	short *right)
{
	*left = 0;
	*right = 0;
	if (hud_area_globals.active)
	{
		*left = (short)MAX(render.camera.window_bounds.x0 - hud_area_globals.window_bounds.x0, 0);
		*right = (short)MAX(hud_area_globals.window_bounds.x1 - render.camera.window_bounds.x1, 0);
	}
}

/* port: whether this view's HUD is split screen's (the game's own for two
or more views: the unit's split-screen HUD, the weapons' elements for it,
the smaller motion sensor, messages and their font), as it is for two or
more local players, and with COMPACT HUD (display.compact_hud) for one. The
weapon's reticle goes by the players alone (hud_weapon.c's crosshairs) */
boolean hud_split_screen_layout(
	void)
{
	static unsigned long read_at = (unsigned long)-1;
	static boolean compact = FALSE;

	/* (two players side by side with SPLIT SCREEN HUD at SAME AS ONE PLAYER fall through to COMPACT HUD's value) */
	if (!ae_hud_style_is_ae()) /* AE hook */
		return local_player_count() > 1;
	if (local_player_count() > 1 && !ae_split_layout_hud_one_player()) /* AE hook */
		return TRUE;
	/* (read again when Settings changes it) */
	if (read_at != ae_config_player_changes()) /* AE hook */
	{
		read_at = ae_config_player_changes(); /* AE hook */
		compact = config_boolean("display.compact_hud") != 0;
	}

	return compact;
}

void hud_zoomed_layout_end(
	rectangle2d const *saved_window_bounds)
{
	render.camera.window_bounds = *saved_window_bounds;
	ae_panels_zoom_element(FALSE); /* AE hook */
}

#endif
/* port: the rectangle a static element is drawn in, in the viewport's
pixels, as hud_draw_static_element draws it (the universal HUD's text goes
by the boxes it borrows: port/linux/game/universal_hud.c); FALSE when it
has no bitmap */
boolean hud_static_element_rectangle(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct static_hud_element_definition const *static_element,
	boolean in_multiplayer,
	real_rectangle2d *rectangle)
{
	struct bitmap_group *bitmap_group;
	struct bitmap_data *bitmap;
	real_rectangle2d const *clip;
	real_rectangle2d default_clip;
	real_rectangle2d bounds;
	boolean is_interface_bitmap;
	point2d point;

	if (static_element->interface_bitmap.index == NONE)
		return FALSE;
	bitmap_group = bitmap_group_get(static_element->interface_bitmap.index);
	bitmap = bitmap_group ? bitmap_group_get_bitmap_from_sequence(static_element->interface_bitmap.index,
		static_element->sequence_index, 0) : NULL;
	if (!bitmap)
		return FALSE;
	is_interface_bitmap = bitmap_group->type == _bitmap_group_type_interface_bitmaps;
	clip = get_sprite_clip_rect(static_element->interface_bitmap.index, static_element->sequence_index, 0);
	if (!clip)
	{
		default_clip.x0 = 0.0f;
		default_clip.y0 = 0.0f;
		default_clip.x1 = is_interface_bitmap ? (real)bitmap->width : 1.0f;
		default_clip.y1 = is_interface_bitmap ? (real)bitmap->height : 1.0f;
		clip = &default_clip;
	}
	hud_calculate_point(local_player_index, absolute_placement, &static_element->placement, NULL,
		in_multiplayer && !TEST_FLAG(static_element->placement.multiplayer_scaling_flags, _hud_dont_scale_offset_bit),
		0.0f, &point);
	hud_calculate_bitmap_bounds(bitmap, absolute_placement->corner, clip, &bounds, is_interface_bitmap);
	/* (as hud_draw_bitmap_with_meter scales it: an MCC map's own bitmap on
	its canvas, mcc_hud_draw.c) */
	{
		real foreign_scale = mcc_hud_foreign_bitmap_scale(&static_element->placement, bitmap);
		real scale_x = static_element->placement.scale.i * foreign_scale;
		real scale_y = static_element->placement.scale.j * foreign_scale;

		rectangle->x0 = point.x + bounds.x0 * scale_x;
		rectangle->x1 = point.x + bounds.x1 * scale_x;
		rectangle->y0 = point.y + bounds.y0 * scale_y;
		rectangle->y1 = point.y + bounds.y1 * scale_y;
	}
	return TRUE;
}

void hud_draw_static_element(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct static_hud_element_definition const *static_element,
	short draw_flags,
	long flash_reference_time)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	struct bitmap_group *bitmap_group;
	struct bitmap_data *bitmap;
	short overlay_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	bitmap_group = bitmap_group_get(
		verify_tag_reference(&static_element->interface_bitmap));
	bitmap = bitmap_group_get_bitmap_from_sequence(
		static_element->interface_bitmap.index,
		static_element->sequence_index,
		0);
	if (_texture_cache_bitmap_get_hardware_format(bitmap, FALSE, TRUE))
	{
		real_rectangle2d const *clip = get_sprite_clip_rect(
			verify_tag_reference(&static_element->interface_bitmap),
			static_element->sequence_index,
			0);
		pixel32 color;
		boolean is_interface_bitmap;

		if (TEST_FLAG(draw_flags, _hud_draw_disabled_bit))
			color = static_element->colors.disabled_color;
		else if (TEST_FLAG(draw_flags, _hud_draw_flashing_bit))
			color = get_flash_color(
				&static_element->colors,
				flash_reference_time);
		else
			color = static_element->colors.color;

		is_interface_bitmap =
			bitmap_group->type == _bitmap_group_type_interface_bitmaps;

		hud_draw_bitmap_with_meter(
			NULL,
			bitmap,
			absolute_placement,
			&static_element->placement,
			clip,
			1.0f,
			0.0f,
			color,
			TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit),
			is_interface_bitmap,
			FALSE);

		for (overlay_index = 0;
			overlay_index < static_element->multitexture_overlays.count;
			overlay_index++)
		{
			struct multitexture_overlay_hud_element_definition const *overlay =
				TAG_BLOCK_GET_ELEMENT(
					&static_element->multitexture_overlays,
					overlay_index,
					struct multitexture_overlay_hud_element_definition);
			real_rectangle2d default_clip;
			real_vector2d xy_scale;
			point2d point;
			real_rectangle2d bounds;

			default_clip.x0 = 0.0f;
			default_clip.x1 = 1.0f;
			default_clip.y0 = 0.0f;
			default_clip.y1 = 1.0f;

			if (is_interface_bitmap)
			{
				default_clip.x1 = (real)bitmap->width;
				default_clip.y1 = (real)bitmap->height;
			}

			if (!clip)
				clip = &default_clip;

			xy_scale = static_element->placement.scale;
			/* port: an imported HUD drawing an MCC map's own bitmap (mcc_hud_draw.c) */
			{
				real foreign_scale = mcc_hud_foreign_bitmap_scale(&static_element->placement, bitmap);

				xy_scale.i *= foreign_scale;
				xy_scale.j *= foreign_scale;
			}

			hud_calculate_point(
				render.local_player_index,
				absolute_placement,
				&static_element->placement,
				NULL,
				TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit) &&
					!TEST_FLAG(
						static_element->placement.multiplayer_scaling_flags,
						_hud_dont_scale_offset_bit),
				0.0f,
				&point);
			hud_calculate_bitmap_bounds(
				bitmap,
				absolute_placement->corner,
				clip,
				&bounds,
				is_interface_bitmap);
			hud_draw_multitexture_overlay(
				overlay,
				local_player_index,
				&point,
				clip,
				&bounds,
				&xy_scale,
				0.0f,
				color);
		}
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 685);

	return;
}

/* port: the left of the last picture drawn (hud_draw.h) */
short hud_draw_last_left;
/* port: what the bitmaps drawn since hud_draw_extent_begin covered, in the
viewport's pixels (the universal HUD's clip count goes under the digits the
stock HUD draws: port/linux/game/universal_hud.c) */
static boolean hud_draw_extent_on;
static boolean hud_draw_extent_any;
static real_rectangle2d hud_draw_extent;

void hud_draw_extent_begin(
	void)
{
	hud_draw_extent_on = TRUE;
	hud_draw_extent_any = FALSE;
}

boolean hud_draw_extent_end(
	real_rectangle2d *extent)
{
	hud_draw_extent_on = FALSE;
	if (hud_draw_extent_any && extent)
		*extent = hud_draw_extent;
	return hud_draw_extent_any;
}
/* port: (and its top: the universal HUD's log, universal_hud.c) */
short hud_draw_last_top;

static void hud_draw_bitmap_internal(
	void *meter_parameters,
	struct bitmap_data const *bitmap,
	point2d const *point,
	real_rectangle2d const *clip,
	real_rectangle2d const *bounds,
	real_vector2d const *xy_scale,
	real theta,
	pixel32 color,
	real reticle_scale)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	real sin_theta;
	real cos_theta;
	struct dynamic_screen_vertex vertices[4];
	struct rasterizer_dynamic_screen_geometry_parameters parameters;
	short vertex_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	sin_theta = (real)sin(theta);
	cos_theta = (real)cos(theta);

	for (vertex_index = 0; vertex_index < 4; vertex_index++)
	{
		real texture_x = ((vertex_index + 1) & 2) ? clip->x1 : clip->x0;
		real texture_y = vertex_index > 1 ? clip->y1 : clip->y0;
		real bound_x = ((vertex_index + 1) & 2) ? bounds->x1 : bounds->x0;
		real bound_y = vertex_index > 1 ? bounds->y1 : bounds->y0;

		vertices[vertex_index].position.x = (real)(point->x + fast_ftol(
			(bound_x*cos_theta-bound_y*sin_theta)*xy_scale->i));
		vertices[vertex_index].position.y = (real)(point->y + fast_ftol(
			(bound_y*cos_theta+bound_x*sin_theta)*xy_scale->j));
		vertices[vertex_index].texture_coordinates.x = texture_x;
		vertices[vertex_index].texture_coordinates.y = texture_y;
		vertices[vertex_index].color = color;
	}

	/* port: where it is drawn (hud_draw_last_left) */
	hud_draw_last_left = SHORT_MAX;
	hud_draw_last_top = SHORT_MAX;
	for (vertex_index = 0; vertex_index < 4; vertex_index++)
	{
		hud_draw_last_left = (short)MIN(hud_draw_last_left, vertices[vertex_index].position.x);
		hud_draw_last_top = (short)MIN(hud_draw_last_top, vertices[vertex_index].position.y);
		if (hud_draw_extent_on)
		{
			if (!hud_draw_extent_any)
			{
				hud_draw_extent.x0 = hud_draw_extent.x1 = vertices[vertex_index].position.x;
				hud_draw_extent.y0 = hud_draw_extent.y1 = vertices[vertex_index].position.y;
				hud_draw_extent_any = TRUE;
			}
			hud_draw_extent.x0 = MIN(hud_draw_extent.x0, vertices[vertex_index].position.x);
			hud_draw_extent.x1 = MAX(hud_draw_extent.x1, vertices[vertex_index].position.x);
			hud_draw_extent.y0 = MIN(hud_draw_extent.y0, vertices[vertex_index].position.y);
			hud_draw_extent.y1 = MAX(hud_draw_extent.y1, vertices[vertex_index].position.y);
		}
	}

	if (reticle_scale != 1.0f)
	{
		point2d center;
		center.x = (render.camera.window_bounds.x1 + render.camera.window_bounds.x0) / 2 -
			render.camera.viewport_bounds.x0;
		center.y = (render.camera.window_bounds.y1 + render.camera.window_bounds.y0) / 2 -
			render.camera.viewport_bounds.y0;

		/* port: scale all pieces around the shot. The passenger camera has
		already moved the reticle away from the centre of the view. */
		passenger_camera_reticle_offset(&center);
		for (vertex_index = 0; vertex_index < 4; vertex_index++)
		{
			vertices[vertex_index].position.x = center.x +
				(vertices[vertex_index].position.x - center.x) * reticle_scale;
			vertices[vertex_index].position.y = center.y +
				(vertices[vertex_index].position.y - center.y) * reticle_scale;
		}
	}

	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_texture_scale[0].i = 1.0f;
	parameters.map_scale[0].j = 1.0f;
	parameters.map_scale[0].i = 1.0f;
	parameters.meter_parameters = meter_parameters;
	parameters.point_sampled = meter_parameters && hud_point_sampled(xy_scale);
	parameters.framebuffer_blend_function =
		_shader_framebuffer_blend_function_alpha_multiply_add;
	parameters.map[0] = (struct bitmap_data *)bitmap;

	if (ae_panels_hiding_ce()) return; /* AE hook */
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 985);

	return;
}

static void hud_top_left_extent_add(short corner, point2d const *point, real_rectangle2d const *bounds,
	real_vector2d const *xy_scale);

static void hud_draw_bitmap_with_meter(
	void *meter_parameters,
	struct bitmap_data const *bitmap,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct hud_placement_definition const *placement,
	real_rectangle2d const *clip,
	real scale,
	real theta,
	pixel32 color,
	boolean in_multiplayer,
	boolean is_interface_bitmap,
	boolean is_crosshair_bitmap)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	real_rectangle2d default_clip;
	real_vector2d xy_scale;
	point2d point;
	real_rectangle2d bounds;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	default_clip.x0 = 0.0f;
	default_clip.x1 = 1.0f;
	default_clip.y0 = 0.0f;
	default_clip.y1 = 1.0f;

	if (is_interface_bitmap)
	{
		default_clip.x1 = (real)bitmap->width;
		default_clip.y1 = (real)bitmap->height;
	}

	if (!clip)
	{
		clip = &default_clip;
	}

	xy_scale.i = placement->scale.i*scale;
	xy_scale.j = placement->scale.j*scale;
	/* port: an imported HUD drawing an MCC map's own bitmap (mcc_hud_draw.c) */
	{
		real foreign_scale = mcc_hud_foreign_bitmap_scale(placement, bitmap);

		xy_scale.i *= foreign_scale;
		xy_scale.j *= foreign_scale;
	}

	hud_calculate_point(
		render.local_player_index,
		absolute_placement,
		placement,
		NULL,
		in_multiplayer && !TEST_FLAG(
			placement->multiplayer_scaling_flags,
			_hud_dont_scale_offset_bit),
		0.0f,
		&point);
	/* port: the crosshairs_draw scope moves only the weapon's reticle */
	if (is_crosshair_bitmap)
		passenger_camera_reticle_offset(&point);
	hud_calculate_bitmap_bounds(
		bitmap,
		absolute_placement->corner,
		clip,
		&bounds,
		is_interface_bitmap);
	hud_top_left_extent_add(absolute_placement->corner, &point, &bounds, &xy_scale);
	hud_draw_bitmap_internal(
		meter_parameters,
		bitmap,
		&point,
		clip,
		&bounds,
		&xy_scale,
		theta,
		color,
		/* port: a reticle at the centre keeps to its aim or its own size
		(view_fov.c) */
		is_crosshair_bitmap && absolute_placement->corner == _hud_anchor_center ?
			ae_crosshair_fov_scale(render.local_player_index) /* AE hook */ : 1.0f);
	if (is_crosshair_bitmap && absolute_placement->corner == _hud_anchor_center) ae_dev_hit_markers_reticle(point.x, point.y, &bounds, &xy_scale, render_fov_reticle_scale(render.local_player_index)); /* AE hook */

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 814);

	return;
}

/* port: the top left corner's elements' extent (hud_top_left_extent_begin,
_end), gathered from the elements drawn meanwhile anchored there whose
middle is in the top left quarter of the HUD's window and that are smaller
than half of it (not an overlay over all of it) */
static boolean hud_top_left_tracking = FALSE;
static boolean hud_top_left_found = FALSE;
static rectangle2d hud_top_left_bounds;

void hud_top_left_extent_begin(
	void)
{
	hud_top_left_tracking = TRUE;
	hud_top_left_found = FALSE;
}

boolean hud_top_left_extent_end(
	rectangle2d *result)
{
	hud_top_left_tracking = FALSE;
	if (hud_top_left_found)
		*result = hud_top_left_bounds;

	return hud_top_left_found;
}

static void hud_top_left_extent_add(
	short corner,
	point2d const *point,
	real_rectangle2d const *bounds,
	real_vector2d const *xy_scale)
{
	rectangle2d drawn;
	rectangle2d window;
	long x0, x1, y0, y1;

	if (!hud_top_left_tracking || corner != _hud_anchor_top_left)
		return;
	x0 = point->x + fast_ftol(MIN(bounds->x0 * xy_scale->i, bounds->x1 * xy_scale->i));
	x1 = point->x + fast_ftol(MAX(bounds->x0 * xy_scale->i, bounds->x1 * xy_scale->i));
	y0 = point->y + fast_ftol(MIN(bounds->y0 * xy_scale->j, bounds->y1 * xy_scale->j));
	y1 = point->y + fast_ftol(MAX(bounds->y0 * xy_scale->j, bounds->y1 * xy_scale->j));
	window = render.camera.window_bounds;
	offset_rectangle2d(&window, -render.camera.viewport_bounds.x0, -render.camera.viewport_bounds.y0);
	if (x1 <= x0 || y1 <= y0 ||
		2 * (x1 - x0) > window.x1 - window.x0 || 2 * (y1 - y0) > window.y1 - window.y0 ||
		(x0 + x1) / 2 >= (window.x0 + window.x1) / 2 || (y0 + y1) / 2 >= (window.y0 + window.y1) / 2)
	{
		return;
	}
	drawn.x0 = (short)x0;
	drawn.x1 = (short)x1;
	drawn.y0 = (short)y0;
	drawn.y1 = (short)y1;
	if (!hud_top_left_found)
		hud_top_left_bounds = drawn;
	else
	{
		hud_top_left_bounds.x0 = MIN(hud_top_left_bounds.x0, drawn.x0);
		hud_top_left_bounds.x1 = MAX(hud_top_left_bounds.x1, drawn.x1);
		hud_top_left_bounds.y0 = MIN(hud_top_left_bounds.y0, drawn.y0);
		hud_top_left_bounds.y1 = MAX(hud_top_left_bounds.y1, drawn.y1);
	}
	hud_top_left_found = TRUE;
}

/* port: xbox_textures.c's: the columns of a texture's first level that show
in a cell of it (texels), FALSE where it cannot tell */
int xgpu_texture_shown_columns(void const *header, long x0, long y0, long x1, long y1, long *first, long *last);

/* port: the shown columns found (hud_element_shown_columns), by bitmap and
cell: they stay as they are while the map is loaded (its bitmaps' pixels),
so the texels are read once; cleared with each new map
(hud_element_bounds_new_map) */
#define HUD_SHOWN_COLUMNS_CACHE_SIZE 16
static struct
{
	struct bitmap_data const *bitmap;
	long cell[4];
	long first;
	long last;
} hud_shown_columns_cache[HUD_SHOWN_COLUMNS_CACHE_SIZE];
static short hud_shown_columns_cache_count = 0;
static short hud_shown_columns_cache_next = 0;

void hud_element_bounds_new_map(
	void)
{
	hud_shown_columns_cache_count = 0;
	hud_shown_columns_cache_next = 0;
}

/* port: the columns of a bitmap's cell that show (xgpu_texture_shown_columns),
remembered; FALSE where the texture cannot tell (or is not loaded yet: asked
again) */
static boolean hud_element_shown_columns(
	struct bitmap_data *bitmap,
	long const cell[4],
	long *first,
	long *last)
{
	short index;

	for (index = 0; index < hud_shown_columns_cache_count; index++)
	{
		if (hud_shown_columns_cache[index].bitmap == bitmap &&
			!csmemcmp(hud_shown_columns_cache[index].cell, cell, sizeof(hud_shown_columns_cache[index].cell)))
		{
			*first = hud_shown_columns_cache[index].first;
			*last = hud_shown_columns_cache[index].last;
			return TRUE;
		}
	}
	if (!xgpu_texture_shown_columns(_texture_cache_bitmap_get_hardware_format(bitmap, FALSE, FALSE),
		cell[0], cell[1], cell[2], cell[3], first, last))
	{
		return FALSE;
	}
	index = hud_shown_columns_cache_next;
	hud_shown_columns_cache_next = (short)((hud_shown_columns_cache_next + 1) % HUD_SHOWN_COLUMNS_CACHE_SIZE);
	hud_shown_columns_cache_count = (short)MIN(hud_shown_columns_cache_count + 1, HUD_SHOWN_COLUMNS_CACHE_SIZE);
	hud_shown_columns_cache[index].bitmap = bitmap;
	csmemcpy(hud_shown_columns_cache[index].cell, cell, sizeof(hud_shown_columns_cache[index].cell));
	hud_shown_columns_cache[index].first = *first;
	hud_shown_columns_cache[index].last = *last;

	return TRUE;
}

/* port: the rectangle an element's bitmap (the group's, the sequence's
first) at its placement is drawn in (the view's coordinates, as
hud_calculate_point's), the way hud_draw_bitmap_with_meter places it: the
element's point, the bitmap's bounds from it by its corner, at the
placement's scale; with shown, only the columns of it that show (where the
texture can tell: its cell can have a clear margin). FALSE for a bitmap not
loaded */
static boolean hud_element_bounds(
	struct hud_absolute_placement_definition const *absolute_placement,
	struct hud_placement_definition const *placement,
	long bitmap_group_index,
	short sequence_index,
	short draw_flags,
	boolean shown,
	rectangle2d *result)
{
	struct bitmap_group *bitmap_group;
	struct bitmap_data *bitmap;
	real_rectangle2d const *clip;
	real_rectangle2d default_clip;
	real_rectangle2d bounds;
	boolean is_interface_bitmap;
	point2d point;

	if (bitmap_group_index == NONE)
		return FALSE;
	bitmap_group = bitmap_group_get(bitmap_group_index);
	bitmap = bitmap_group_get_bitmap_from_sequence(bitmap_group_index, sequence_index, 0);
	if (!bitmap)
		return FALSE;
	is_interface_bitmap = bitmap_group->type == _bitmap_group_type_interface_bitmaps;
	clip = get_sprite_clip_rect(bitmap_group_index, sequence_index, 0);
	default_clip.x0 = 0.0f;
	default_clip.x1 = is_interface_bitmap ? (real)bitmap->width : 1.0f;
	default_clip.y0 = 0.0f;
	default_clip.y1 = is_interface_bitmap ? (real)bitmap->height : 1.0f;
	if (!clip)
		clip = &default_clip;
	hud_calculate_point(
		render.local_player_index,
		absolute_placement,
		placement,
		NULL,
		TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit) &&
			!TEST_FLAG(placement->multiplayer_scaling_flags, _hud_dont_scale_offset_bit),
		0.0f,
		&point);
	hud_calculate_bitmap_bounds(bitmap, absolute_placement->corner, clip, &bounds, is_interface_bitmap);
	/* (the cell's texels, its first column at the bounds' left) */
	if (shown)
	{
		real texels = is_interface_bitmap ? 1.0f : (real)bitmap->width;
		real texels_down = is_interface_bitmap ? 1.0f : (real)bitmap->height;
		long cell[4];
		long first;
		long last;

		cell[0] = fast_ftol(clip->x0 * texels + 0.5f);
		cell[1] = fast_ftol(clip->y0 * texels_down + 0.5f);
		cell[2] = fast_ftol(clip->x1 * texels + 0.5f);
		cell[3] = fast_ftol(clip->y1 * texels_down + 0.5f);
		if (hud_element_shown_columns(bitmap, cell, &first, &last))
		{
			real left = bounds.x0;

			bounds.x0 = left + (real)(first - cell[0]);
			bounds.x1 = left + (real)(last - cell[0]);
		}
	}
	result->x0 = (short)(point.x + fast_ftol(bounds.x0 * placement->scale.i));
	result->x1 = (short)(point.x + fast_ftol(bounds.x1 * placement->scale.i));
	result->y0 = (short)(point.y + fast_ftol(bounds.y0 * placement->scale.j));
	result->y1 = (short)(point.y + fast_ftol(bounds.y1 * placement->scale.j));

	return result->x1 > result->x0 && result->y1 > result->y0;
}

/* port: the rectangle hud_draw_static_element draws an element's bitmap in
(hud_element_bounds) */
boolean hud_static_element_bounds(
	struct hud_absolute_placement_definition const *absolute_placement,
	struct static_hud_element_definition const *static_element,
	short draw_flags,
	rectangle2d *result)
{
	return hud_element_bounds(absolute_placement, &static_element->placement,
		static_element->interface_bitmap.index, static_element->sequence_index, draw_flags, FALSE, result);
}

/* port: the rectangle hud_draw_meter draws a meter's bitmap in, full: the
columns of it that show (hud_element_bounds) */
boolean hud_meter_element_bounds(
	struct hud_absolute_placement_definition const *absolute_placement,
	struct meter_hud_element_definition const *meter,
	short draw_flags,
	rectangle2d *result)
{
	return hud_element_bounds(absolute_placement, &meter->placement,
		meter->meter_bitmap.index, meter->sequence_index, draw_flags, TRUE, result);
}

/* ---------- private code */

static real_rectangle2d const *get_sprite_clip_rect(
	long bitmap_group_index,
	short sequence_index,
	short frame_index)
{
	real_rectangle2d const *result = NULL;
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	if (bitmap_group_index!=NONE && sequence_index!=NONE && frame_index!=NONE)
	{
		struct bitmap_group *group = bitmap_group_get(bitmap_group_index);

		/* port: no sequence below the first, and no sprite from a negative
		sprite count or frame (all the map's) */
		if (sequence_index>=0 && sequence_index<group->sequences.count)
		{
			struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
				&group->sequences, sequence_index, struct bitmap_group_sequence);
			long sprite_count = sequence->sprites.count;

			if (sprite_count>0 && frame_index>=0)
			{
				struct bitmap_group_sprite *sprite = TAG_BLOCK_GET_ELEMENT(
					&sequence->sprites, frame_index%sprite_count, struct bitmap_group_sprite);

				result = &sprite->bounds;
			}
		}
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 100);

	return result;
}

static void hud_calculate_bitmap_bounds(
	struct bitmap_data const *bitmap,
	short placement_type,
	real_rectangle2d const *clip,
	real_rectangle2d *bounds,
	boolean is_interface_bitmap)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	real width;
	real height;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	width = (clip->x1-clip->x0)*(is_interface_bitmap ? 1 : bitmap->width);
	height = (clip->y1-clip->y0)*(is_interface_bitmap ? 1 : bitmap->height);

	/* port: MCC-only bounds for its additional HUD anchors. */
	if (mcc_hud_anchor_bounds(placement_type, width, height, bounds))
		return;

	switch (placement_type)
	{
	case _hud_anchor_top_left:
		bounds->x0 = 0.0f;
		bounds->x1 = width;
		bounds->y0 = 0.0f;
		bounds->y1 = height;
		break;

	case _hud_anchor_top_right:
		bounds->x0 = -width;
		bounds->x1 = 0.0f;
		bounds->y0 = 0.0f;
		bounds->y1 = height;
		break;

	case _hud_anchor_bottom_left:
		bounds->x0 = 0.0f;
		bounds->x1 = width;
		bounds->y0 = -height;
		bounds->y1 = 0.0f;
		break;

	case _hud_anchor_bottom_right:
		bounds->x0 = -width;
		bounds->x1 = 0.0f;
		bounds->y0 = -height;
		bounds->y1 = 0.0f;
		break;

	case _hud_anchor_center:
		bounds->x0 = width*-0.5f;
		bounds->x1 = width*0.5f;
		bounds->y0 = height*-0.5f;
		bounds->y1 = height*0.5f;
		break;

	default:
		match_assert("c:\\halo\\SOURCE\\interface\\hud_draw.c", 904, !"unreachable");
		break;
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 907);

	return;
}

void hud_draw_bitmap_direct(
	struct bitmap_data const *bitmap,
	short placement,
	point2d const *point,
	real_rectangle2d const *clip,
	real scale,
	real theta,
	pixel32 color,
	boolean is_interface_bitmap)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	real_rectangle2d default_clip;
	real_vector2d xy_scale;
	real_rectangle2d bounds;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	default_clip.x0 = 0.0f;
	default_clip.x1 = 1.0f;
	default_clip.y0 = 0.0f;
	default_clip.y1 = 1.0f;

	if (is_interface_bitmap)
	{
		default_clip.x1 = (real)bitmap->width;
		default_clip.y1 = (real)bitmap->height;
	}

	if (!clip)
	{
		clip = &default_clip;
	}

	xy_scale.i = scale;
	xy_scale.j = scale;

	hud_calculate_bitmap_bounds(
		bitmap,
		placement,
		clip,
		&bounds,
		is_interface_bitmap);
	hud_top_left_extent_add(placement, point, &bounds, &xy_scale);
	hud_draw_bitmap_internal(
		NULL,
		bitmap,
		point,
		clip,
		&bounds,
		&xy_scale,
		theta,
		color,
		1.0f);

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 856);

	return;
}

void hud_draw_meter(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct meter_hud_element_definition const *meter,
	byte min_value,
	byte max_value,
	short draw_flags,
	real reference_time,
	real reference_value)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	struct bitmap_group *bitmap_group;
	struct bitmap_data *bitmap;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	bitmap_group = bitmap_group_get(
		verify_tag_reference(&meter->meter_bitmap));
	bitmap = bitmap_group_get_bitmap_from_sequence(
		meter->meter_bitmap.index,
		meter->sequence_index,
		0);
	if (_texture_cache_bitmap_get_hardware_format(bitmap, FALSE, TRUE))
	{
		real_rectangle2d const *clip = get_sprite_clip_rect(
			verify_tag_reference(&meter->meter_bitmap),
			meter->sequence_index,
			0);
		boolean is_interface_bitmap =
			bitmap_group->type == _bitmap_group_type_interface_bitmaps;
		short min_alpha = MAX(meter->minimum_value,
			PIN(fast_ftol_C(meter->alpha_multiplier*min_value + meter->alpha_bias), 0, UNSIGNED_CHAR_MAX));
		short max_alpha = MAX(meter->minimum_value,
			PIN(fast_ftol_C(meter->alpha_multiplier*max_value + meter->alpha_bias), 0, UNSIGNED_CHAR_MAX));
		struct rasterizer_meter_parameters meter_parameters;

		if (TEST_FLAG(draw_flags, _hud_draw_disabled_bit))
		{
			meter_parameters.gradient_min_color = 0;
			meter_parameters.flash_color = 0;
			meter_parameters.gradient_max_color = 0;
		}
		else if (!TEST_FLAG(meter->meter_flags, _hud_meter_switch_color_on_state_change_bit))
		{
			real fade = reference_time<0.0f ? 0.0f : PIN(1.0f-reference_time, 0.0f, 1.0f);
			real_rgb_color flash_color;

			pixel32_to_real_rgb_color(meter->flash_color, &flash_color);
			flash_color.red *= fade;
			flash_color.green *= fade;
			flash_color.blue *= fade;

			meter_parameters.gradient_min_color = (meter->min_color&0xFFFFFF) | (min_alpha<<24);
			meter_parameters.gradient_max_color = meter->max_color&0xFFFFFF;
			meter_parameters.flash_color = (real_rgb_color_to_pixel32(&flash_color)&0xFFFFFF) | (max_alpha<<24);
		}
		else if (TEST_FLAG(draw_flags, _hud_draw_flashing_bit))
		{
			if (TEST_FLAG(meter->meter_flags, _hud_meter_interpolates_between_min_max_bit))
			{
				real_rgb_color min_color;
				real_rgb_color max_color;
				real_rgb_color color;
				real interpolation_value;

				pixel32_to_real_rgb_color(meter->min_color, &min_color);
				pixel32_to_real_rgb_color(meter->max_color, &max_color);
				if (TEST_FLAG(meter->meter_flags, _hud_meter_invert_interpolation_value_bit))
					interpolation_value = 1.0f-reference_value;
				else
					interpolation_value = reference_value;
				rgb_colors_interpolate(&color, 0, &min_color, &max_color, interpolation_value);

				meter_parameters.gradient_min_color = real_rgb_color_to_pixel32(&color) | (min_alpha<<24);
				meter_parameters.gradient_max_color = real_rgb_color_to_pixel32(&color);
				meter_parameters.flash_color = min_alpha<<24;
			}
			else
			{
				meter_parameters.gradient_min_color = (meter->max_color&0xFFFFFF) | (min_alpha<<24);
				meter_parameters.flash_color = min_alpha<<24;
				meter_parameters.gradient_max_color = meter->max_color&0xFFFFFF;
			}
		}
		else
		{
			meter_parameters.gradient_min_color = (min_alpha<<24) | (meter->min_color&0xFFFFFF);
			meter_parameters.flash_color = min_alpha<<24;
			meter_parameters.gradient_max_color = meter->min_color&0xFFFFFF;
		}

		meter_parameters.background_color =
			((UNSIGNED_CHAR_MAX - (meter->empty_color>>24))<<24) | (meter->empty_color&0xFFFFFF);
		/* port: the meter's fade and opacity taken within [0, 1], as the
		tool keeps them: a Halo PC map's may be past them (Chronopolis's
		weapon meters), which asserted */
		meter_parameters.tint_color = real_alpha_intensity_to_pixel32(
			PIN(meter->fade, 0.0f, 1.0f),
			PIN(1.0f-meter->opacity, 0.0f, 1.0f));
		meter_parameters.gradient = 1.0f;
		meter_parameters.flash_color_is_negative = FALSE;
		meter_parameters.tint_mode_2 = TRUE;

		hud_draw_bitmap_with_meter(
			&meter_parameters,
			bitmap,
			absolute_placement,
			&meter->placement,
			clip,
			1.0f,
			0.0f,
			0xFFFFFFFF,
			TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit),
			is_interface_bitmap,
			FALSE);
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 428);

	return;
}

void hud_draw_numbers(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct number_hud_element_definition const *numbers,
	short value,
	short decimal_value,
	short draw_flags,
	long flash_reference_time,
	real override_scale)
{
	long return_eip = get_return_eip();
	long stack_buffer[STACK_BUFFER_LENGTH];
	long hud_number_index;

	csmemset(stack_buffer, 0x62, sizeof(stack_buffer));

	hud_number_index = interface_get_tag_index(_interface_hud_digits);
	if (hud_number_index != NONE)
	{
		struct hud_number_definition const *hud_number =
			hud_number_definition_get(hud_number_index);
		struct bitmap_group const *bitmap_group =
			bitmap_group_get(hud_number->number_bitmap.index);
		struct bitmap_data *source_bitmap = bitmap_group_get_bitmap_from_sequence(
			hud_number->number_bitmap.index,
			0,
			0);
		boolean kilometers = value > 999;
		/* port: the Xbox's digits are sprites of one bitmap, and the asserts
		below check that sheet. A Custom Edition map's digit can be its own
		bitmap, with no sprites or with a sprite that names that bitmap.
		Those draw from the bitmap the digit names. */
		boolean digits_on_one_bitmap = FALSE;
		long sprite_index;

		if (source_bitmap && bitmap_group->sequences.count > 0)
		{
			struct bitmap_group_sequence const *sequence = TAG_BLOCK_GET_ELEMENT(
				&bitmap_group->sequences, 0, struct bitmap_group_sequence);

			if (sequence->sprites.count > 0)
			{
				digits_on_one_bitmap = TRUE;
				for (sprite_index = 0; sprite_index < sequence->sprites.count; sprite_index++)
				{
					struct bitmap_group_sprite const *sprite = TAG_BLOCK_GET_ELEMENT(
						&sequence->sprites, sprite_index, struct bitmap_group_sprite);
					struct bitmap_data const *sprite_bitmap = NULL;

					if (sprite->bitmap_index >= 0 &&
						sprite->bitmap_index < bitmap_group->bitmaps.count)
					{
						sprite_bitmap = TAG_BLOCK_GET_ELEMENT(
							&bitmap_group->bitmaps,
							sprite->bitmap_index,
							struct bitmap_data);
					}
					if (sprite_bitmap != source_bitmap)
					{
						digits_on_one_bitmap = FALSE;
						break;
					}
				}
			}
		}

		if (_texture_cache_bitmap_get_hardware_format(source_bitmap, FALSE, TRUE))
		{
			boolean negative = value < 0;
			real digit_count = (real)(numbers->digits +
				(numbers->fractional_digits && decimal_value != NONE ?
					MIN(numbers->fractional_digits, 4) + 1 : 0));
			real decimal_point_width = (real)(numbers->fractional_digits ?
				hud_number->decimal_point_width : 0);
			real scale;
			real digit_scale;
			/* port: CE pairs which use half-size digit spacing keep their authored anchor. */
			short integer_advance = TEST_FLAG(draw_flags, _hud_draw_half_digit_advance_bit) ?
				(hud_number->screen_width + 1) / 2 : hud_number->screen_width;
			point2d origin;
			point2d cursor;
			short digit_index;

			if (override_scale > 0.0f)
			{
				scale = override_scale;
			}
			else
			{
				scale = hud_globals_get_scale(
					TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit));
			}
			scale *= ae_hud_number_scale(hud_number->screen_width); /* AE hook */
			if (TEST_FLAG(numbers->placement.multiplayer_scaling_flags, _hud_port_high_resolution_scale_bit))
				scale *= 0.5f;
			/* port: the digits' bitmap drawn at its HUD scale, their spacing
			(the HUD number's widths, in pixels of the screen) at the HUD's (AE: its Custom Edition maps
			load through ae_map_share.c, never custom_edition_cache.c's tags) */
			digit_scale = scale*hud_bitmap_group_scale(hud_number->number_bitmap.index); /* AE hook */
			/* port: an MCC map's HUD canvas (mcc_hud.c), for its own digits
			(copied-in ones, Firefight's weapons', keep their native size) */
			if (mcc_hud_digits_on_canvas(bitmap_group))
				digit_scale *= mcc_hud_canvas_scale();

			if (TEST_FLAG(numbers->number_flags, _hud_number_show_trailing_m_bit))
			{
				digit_count += 1.0f;
				if (kilometers)
				{
					decimal_value = value*10;
					value /= 1000;
				}
			}
			value = abs(value);

			hud_calculate_point(
				local_player_index,
				absolute_placement,
				&numbers->placement,
				NULL,
				TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit),
				0.0f,
				&origin);

			/* port: MCC edge-center number alignment; native anchors keep their cases. */
			if (!mcc_hud_anchor_number(absolute_placement->corner,
				((digit_count-1.0f)*hud_number->screen_width+decimal_point_width)*scale,
				origin.x, &cursor.x))
			switch (absolute_placement->corner)
			{
			case _hud_anchor_top_left:
			case _hud_anchor_bottom_left:
				cursor.x = (short)(((digit_count-2.0f)*hud_number->screen_width +
					decimal_point_width)*scale + origin.x);
				break;

			case _hud_anchor_center:
				cursor.x = (short)(((digit_count-1.0f)*hud_number->screen_width +
					decimal_point_width)*scale*0.5f + origin.x);
				break;

			default:
				match_assert(
					"c:\\halo\\SOURCE\\interface\\hud_draw.c",
					493,
					!"unreachable");
			case _hud_anchor_top_right:
			case _hud_anchor_bottom_right:
				cursor.x = origin.x;
				break;
			}

			if (source_bitmap)
			{
				pixel32 color;

				if (TEST_FLAG(draw_flags, _hud_draw_disabled_bit))
					color = numbers->colors.disabled_color;
				else if (TEST_FLAG(draw_flags, _hud_draw_flashing_bit))
					color = get_flash_color(&numbers->colors, flash_reference_time);
				else
					color = numbers->colors.color;

				if (TEST_FLAG(numbers->number_flags, _hud_number_show_trailing_m_bit))
				{
					struct bitmap_data const *number_bitmap;
					real_rectangle2d const *clip;
					point2d point;

					point.x = cursor.x;
					point.y = origin.y;
					number_bitmap = NULL;
					clip = NULL;
					hud_retrieve_bitmap_and_bounding_rect(
						hud_number->number_bitmap.index,
						0,
						kilometers ? _hud_number_kilometers_index : _hud_number_meters_index,
						&number_bitmap,
						&clip);
					if (number_bitmap)
					{
						match_assert(
							"c:\\halo\\SOURCE\\interface\\hud_draw.c",
							515,
							!digits_on_one_bitmap || source_bitmap==number_bitmap);
						hud_draw_bitmap_direct(
							number_bitmap,
							absolute_placement->corner,
							&point,
							clip,
							digit_scale,
							0.0f,
							color,
							bitmap_group->type == _bitmap_group_type_interface_bitmaps);
					}
					cursor.x = (short)(cursor.x - hud_number->screen_width*scale);
				}

				if (numbers->fractional_digits && decimal_value >= 0)
				{
					short fractional_digits = MIN(numbers->fractional_digits, 4);

					for (digit_index = fractional_digits; digit_index < 4; digit_index++)
					{
						decimal_value /= 10;
					}

					for (digit_index = 0; digit_index < fractional_digits; digit_index++)
					{
						struct bitmap_data const *number_bitmap;
						real_rectangle2d const *clip;
						point2d point;

						point.x = cursor.x;
						point.y = origin.y;
						number_bitmap = NULL;
						clip = NULL;
						hud_retrieve_bitmap_and_bounding_rect(
							hud_number->number_bitmap.index,
							0,
							decimal_value % 10,
							&number_bitmap,
							&clip);
						if (number_bitmap)
						{
							match_assert(
								"c:\\halo\\SOURCE\\interface\\hud_draw.c",
								539,
								!digits_on_one_bitmap || source_bitmap==number_bitmap);
							hud_draw_bitmap_direct(
								number_bitmap,
								absolute_placement->corner,
								&point,
								clip,
								digit_scale,
								0.0f,
								color,
								bitmap_group->type == _bitmap_group_type_interface_bitmaps);
						}
						cursor.x = (short)(cursor.x - hud_number->screen_width*scale);
						decimal_value /= 10;
					}

					cursor.x = (short)(cursor.x + hud_number->screen_width*scale);
					cursor.x = (short)(cursor.x - hud_number->decimal_point_width*scale);

					{
						struct bitmap_data const *number_bitmap;
						real_rectangle2d const *clip;
						point2d point;

						point.x = cursor.x;
						point.y = origin.y;
						number_bitmap = NULL;
						clip = NULL;
						hud_retrieve_bitmap_and_bounding_rect(
							hud_number->number_bitmap.index,
							0,
							_hud_number_decimal_index,
							&number_bitmap,
							&clip);
						if (number_bitmap)
						{
							match_assert(
								"c:\\halo\\SOURCE\\interface\\hud_draw.c",
								556,
								!digits_on_one_bitmap || source_bitmap==number_bitmap);
							hud_draw_bitmap_direct(
								number_bitmap,
								absolute_placement->corner,
								&point,
								clip,
								digit_scale,
								0.0f,
								color,
								bitmap_group->type == _bitmap_group_type_interface_bitmaps);
						}
						cursor.x = (short)(cursor.x - hud_number->screen_width*scale);
					}
				}

				for (digit_index = 0; digit_index < numbers->digits; digit_index++)
				{
					short digit = value % 10;
					struct bitmap_data const *number_bitmap;
					real_rectangle2d const *clip;
					point2d point;

					if (!value && !TEST_FLAG(numbers->number_flags, _hud_number_show_all_leading_zeros_bit))
						break;

					point.x = cursor.x;
					point.y = origin.y;
					number_bitmap = NULL;
					clip = NULL;
					hud_retrieve_bitmap_and_bounding_rect(
						hud_number->number_bitmap.index,
						0,
						digit,
						&number_bitmap,
						&clip);
					if (number_bitmap)
					{
						match_assert(
							"c:\\halo\\SOURCE\\interface\\hud_draw.c",
							575,
							!digits_on_one_bitmap || source_bitmap==number_bitmap);
						hud_draw_bitmap_direct(
							number_bitmap,
							absolute_placement->corner,
							&point,
							clip,
							digit_scale,
							0.0f,
							color,
							bitmap_group->type == _bitmap_group_type_interface_bitmaps);
					}
					cursor.x = (short)(cursor.x - integer_advance*scale); /* port: CE paired digit spacing */
					value /= 10;
				}

				if (negative)
				{
					struct bitmap_data const *number_bitmap;
					real_rectangle2d const *clip;
					point2d point;

					point.x = cursor.x;
					point.y = origin.y;
					number_bitmap = NULL;
					clip = NULL;
					hud_retrieve_bitmap_and_bounding_rect(
						hud_number->number_bitmap.index,
						0,
						_hud_number_negative_sign_index,
						&number_bitmap,
						&clip);
					if (number_bitmap)
					{
						match_assert(
							"c:\\halo\\SOURCE\\interface\\hud_draw.c",
							595,
							!digits_on_one_bitmap || source_bitmap==number_bitmap);
						hud_draw_bitmap_direct(
							number_bitmap,
							absolute_placement->corner,
							&point,
							clip,
							digit_scale,
							0.0f,
							color,
							bitmap_group->type == _bitmap_group_type_interface_bitmaps);
					}
				}
			}
#ifndef HALO_CUSTOM_EDITION
#undef digit_scale
#endif
		}
	}

	match_assert_stack_frame("c:\\halo\\SOURCE\\interface\\hud_draw.c", 602);

	return;
}

/* port: where hud_draw_numbers would draw a number (the view's
coordinates): from the placement's point to the right of its last
character (the "m"), as tall as a digit; FALSE when it would draw none */
boolean hud_numbers_bounds(
	short local_player_index,
	struct hud_absolute_placement_definition const *absolute_placement,
	struct number_hud_element_definition const *numbers,
	short decimal_value,
	short draw_flags,
	real override_scale,
	rectangle2d *bounds)
{
	long hud_number_index = interface_get_tag_index(_interface_hud_digits);
	struct hud_number_definition const *hud_number;
	struct bitmap_data const *digit_bitmap = NULL;
	real_rectangle2d const *clip = NULL;
	real digit_count;
	real decimal_point_width;
	real scale;
	real width;
	point2d origin;

	if (hud_number_index == NONE)
		return FALSE;
	hud_number = hud_number_definition_get(hud_number_index);
	hud_retrieve_bitmap_and_bounding_rect(hud_number->number_bitmap.index, 0, 0, &digit_bitmap, &clip);
	if (!digit_bitmap || !clip)
		return FALSE;

	/* (as hud_draw_numbers counts and places them) */
	digit_count = (real)(numbers->digits +
		(numbers->fractional_digits && decimal_value != NONE ? MIN(numbers->fractional_digits, 4) + 1 : 0));
	if (TEST_FLAG(numbers->number_flags, _hud_number_show_trailing_m_bit))
		digit_count += 1.0f;
	decimal_point_width = (real)(numbers->fractional_digits ? hud_number->decimal_point_width : 0);
	scale = override_scale > 0.0f ? override_scale :
		hud_globals_get_scale(TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit));
	scale *= ae_hud_number_scale(hud_number->screen_width); /* AE hook */
	hud_calculate_point(local_player_index, absolute_placement, &numbers->placement, NULL,
		TEST_FLAG(draw_flags, _hud_draw_in_multiplayer_bit), 0.0f, &origin);
	width = ((digit_count - 1.0f) * hud_number->screen_width + decimal_point_width) * scale +
		(clip->x1 - clip->x0) * digit_bitmap->width * scale;

	switch (absolute_placement->corner)
	{
	case _hud_anchor_center:
		bounds->x0 = (short)(origin.x - width * 0.5f);
		break;

	case _hud_anchor_top_right:
	case _hud_anchor_bottom_right:
		bounds->x0 = (short)(origin.x - width);
		break;

	default:
		bounds->x0 = origin.x;
		break;
	}
	bounds->x1 = (short)(bounds->x0 + width + 0.5f);
	bounds->y0 = origin.y;
	bounds->y1 = (short)(origin.y + (clip->y1 - clip->y0) * digit_bitmap->height * scale + 0.5f);

	return TRUE;
}
