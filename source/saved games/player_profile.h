/*
PLAYER_PROFILE.H

header included in hcex build.
*/

#ifndef __PLAYER_PROFILE_H
#define __PLAYER_PROFILE_H
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	MAXIMUM_PLAYER_PROFILE_NAME_LENGTH = 12,
	NUMBER_OF_SINGLE_PLAYER_LEVELS = 10,
	NUMBER_OF_DEFAULT_PROFILES = 2,
	NUMBER_OF_LOOK_SENSITIVITY_SETTINGS = 10,
	/* port: the port's Look Sensitivity, 1 to 15 (player_ui.c's tables) */
	PORT_NUMBER_OF_LOOK_SENSITIVITY_SETTINGS = 15
};

enum
{
	_player_profile_default_profile_bit = 0
};

/* January button mappings; the swap names are reconstructed from the
   actual button table, not later-game preset ordinals. */
enum
{
	_button_preset_standard = 0,
	_button_preset_swap_triggers,
	_button_preset_swap_a_and_left_trigger,
	_button_preset_swap_b_and_left_trigger,
	_button_preset_swap_b_and_right_thumb,
	/* port: Anniversary's (and the Master Chief Collection's) layouts */
	_button_preset_bumper_jumper,
	/* port: Fishsticks: zoom on the left trigger and melee on the right
	thumbstick's button, grenade throw on the right bumper, crouch on B, grenade switch on the pad's left
	(after this fork's own, whose numbers saved profiles keep) */
	_button_preset_fishsticks,
	/* port: Recon: the standard buttons, with action and reload on the right
	bumper, grenade switch on the left and the flashlight on X */
	_button_preset_recon,
	/* port (Arena Evolved): its own layouts after OpenCE's (0.5.0 moved them past
	_button_preset_recon, which is the Master Chief Collection's Hero: a 0.4.x
	profile is renumbered once, port/linux/game/ae_layout_numbers.h).
	The Master Chief Collection's Recon */
	_button_preset_mcc_recon,
	_button_preset_the_duke,
	_button_preset_anniversary,
	/* port: the Master Chief Collection's Universal Reclaimer */
	_button_preset_universal_reclaimer,
	_button_preset_universal_zoom_and_shoot,
	_button_preset_universal_bump_and_jump,
	_button_preset_universal_green_fingers,
	/* port (ChupathingyCE): the player's own, from the Controls screen (config.toml's
	controls.controller_layout). Arena Evolved 0.7.0: a stored preset (15), listed in its
	BUTTON LAYOUT; the buttons are still set in the classic Controls screen */
	_button_preset_custom,
	/* port (Content Evolved): the layouts of its own, after Arena Evolved's (its bumper jumper and reclaimer differ from
	the ones above, so they are listed as CE's; a profile of its build is moved once: ae_layout_numbers.h) */
	_button_preset_ce_boxer,
	_button_preset_ce_green_thumb,
	_button_preset_ce_bumper_jumper,
	_button_preset_ce_reclaimer,
	NUMBER_OF_BUTTON_PRESETS
};

/* Arena Evolved 0.7.8: a new profile's button layout, the Master Chief Collection's Universal Reclaimer (a profile that
exists keeps its own) */
#define NEW_PROFILE_BUTTON_PRESET _button_preset_universal_reclaimer /* AE hook */

enum
{
	_joystick_preset_standard = 0,
	_joystick_preset_south_paw,
	_joystick_preset_legacy,
	_joystick_preset_legacy_south_paw,
	NUMBER_OF_JOYSTICK_PRESETS
};

/* ---------- macros */

/* ---------- structures */

struct player_profile_controller_settings
{
	byte button_preset;
	byte joystick_preset;
	byte look_sensitivity;
	boolean invert_look;
	boolean vibration_disabled;
	boolean flight_stick_aircraft_controls;
	boolean autocenter;
	boolean ingame_help_disabled;
};

struct player_profile
{
	wchar_t player_name[MAXIMUM_PLAYER_PROFILE_NAME_LENGTH];
	short primary_color_index;
	word flags;
	byte single_player_map_flags[NUMBER_OF_SINGLE_PLAYER_LEVELS];
	short last_single_player_map_played;
	struct player_profile_controller_settings controller_settings;
};

/* ---------- prototypes/PLAYER_PROFILE.C */

void player_profiles_initialize(
	void);
void player_profiles_dispose(
	void);
long player_profile_get_random_color(
	void);
long player_profile_get_random_good_color(
	void);
boolean player_profile_get_enclosing_directory_path(
	long profile,
	char *full_path);
boolean player_profile_get(
	long player_profile_index,
	struct player_profile *profile);
void player_profile_save(
	long player_profile_index,
	struct player_profile *profile);
/* port: waits for the asynchronous write a save started (a rename's folder move is part of it) */
void player_profile_wait_for_writes(
	void);
void player_profile_get_highest_completed_solo_level(
	struct player_profile *profile,
	short *level,
	short *difficulty);
word player_profile_number_of_available_primary_colors(
	void);
real_rgb_color player_profile_get_rgb_color(
	long color_index);
void player_profile_save_level_completed(
	short local_player_index);
void player_profiles_enumerate_available_to_local_player_index(
	short local_player_index,
	word *number_of_profiles,
	long *player_profile_indices,
	boolean include_default_profiles);

void player_profile_delete(
	long player_profile_index);
boolean player_profile_get_from_path(
	char *full_path,
	struct player_profile *profile);
long player_profile_new(
	short local_player_index,
	wchar_t *name);
real_argb_color player_profile_get_argb_color(
	long color_index);
void player_profile_save_last_level_played(
	short local_player_index);

/* ---------- globals */

/* ---------- public code */

#endif // __PLAYER_PROFILE_H
