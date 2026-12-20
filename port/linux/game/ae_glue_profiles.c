/*
AE_GLUE_PROFILES.C

The profiles' glue (ae_glue_profiles.h): what upstream's PC menus do with
profiles (port/linux/game/menu_functions.c), from C with no widget:

- the list: profile_list_read (menu_functions.c :1979): the profiles enumerated
  for no particular player (player_profiles_enumerate_available_to_local_player_index
  NONE, the default profiles left out), those with the valid bit, each read
  with player_profile_get;
- a switch: profile_choose (:2104): player_profile_get, then
  player_ui_set_active_player_profile, and for player 1
  player_ui_remember_player1_profile(TRUE);
- a new profile: pc_menu_profile_edit_begin (:683): player_profile_new(0, name)
  (11 characters at most: its name[11] = 0);
- the controls: profile_setting_field (:317): the controller settings' fields,
  vibration stored as vibration_disabled;
- saving: profile_save_changes (:4815) saves through upstream's one edit
  buffer (player_ui_save_profile), then gives the game's copy of the profile
  the controller settings (player_ui_set_active_player_profile). AE has no
  edit buffer: it reads the file, changes its fields, writes it
  (player_profile_save) and gives the game's copy the same fields. Upstream's
  one-edit-at-a-time rule (settings_without_profile, :554; "PLAYER n IS
  EDITING") is kept from the other side: while a player's upstream profile
  edit is held (its buffer open and their profile edit screen up, as
  menu_functions.c's profile_edit_held_by), AE saves nothing.

A guest has no profile (its index NONE, as upstream's players 2-4 without
one): the game's copy is a new profile's defaults (player_profile_new's), and
player_profile_save never writes an index of NONE.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries.h"
#include "interface/player_ui.h"
#include "interface/ui_widget.h"
#include "main/main.h"
#include "networking/network_connection.h"
#include "saved games/player_profile.h"
#include "saved games/saved_game_files.h"
#include "ae_glue_player_settings.h"
#include "ae_glue_profiles.h"
#include "ae_profiles_cache_rules.h"
#include "ae_layout_numbers.h"
#include "ae_strings.h"
#include "../src/ae_draw.h"

void platform_log(char const *format, ...);
unsigned long system_milliseconds(void);
static void profiles_changed(void);
/* ui_widget.c's (menu_functions.c declares it the same way) */
boolean ui_widget_port_local_player_screen_in(short local_player_index, char const *path_part);

enum
{
	LOCAL_PLAYERS = 4,
	/* player_profile.c's DEFAULT_LOOK_SENSITIVITY (private to it), a new profile's */
	NEW_PROFILE_LOOK_SENSITIVITY = 3,
	/* player_profile.c's: every difficulty of a level (NUMBER_OF_GAME_DIFFICULTY_LEVELS bits) */
	ALL_DIFFICULTIES = 0x0F
};

typedef char ae_profiles_local_players_match[LOCAL_PLAYERS == MAXIMUM_NUMBER_OF_LOCAL_PLAYERS ? 1 : -1];
typedef char ae_profiles_wchar_is_ucs2[sizeof(wchar_t) == 2 ? 1 : -1];

/* the local players playing as guests (this glue's ae_profile_guest; a profile chosen since, by anything, ends it) */
static boolean guests[LOCAL_PLAYERS];
/* each guest start counted: a new guest in the same place is another player (their settings start afresh) */
static int guest_generation[LOCAL_PLAYERS];

static struct ae_result succeeded(void)
{
	struct ae_result result;

	result.ok = 1;
	result.reason[0] = 0;
	return result;
}

/* a failure, its reason logged with the call (a NULL call: not logged, the caller logs) */
static struct ae_result failed(const char *call, int reason)
{
	struct ae_result result;

	result.ok = 0;
	snprintf(result.reason, sizeof(result.reason), "%s", ae_string(reason));
	if (call)
		platform_log("ae profiles: %s: %s", call, result.reason);
	return result;
}

/* a profile's saved game file index from the API's int (its 32 bits as they are; -1 NONE) */
static long file_index(int index)
{
	return index == -1 ? NONE : (long)(unsigned int)index;
}

/* the name as UTF-8 (the profile's characters are UCS-2) */
static void name_to_utf8(const wchar_t *name, char *text, size_t size)
{
	size_t used = 0;
	short index;

	for (index = 0; index < MAXIMUM_PLAYER_PROFILE_NAME_LENGTH && name[index]; index++)
	{
		unsigned int c = (unsigned short)name[index];
		char bytes[3];
		size_t length;

		if (c < 0x80)
		{
			bytes[0] = (char)c;
			length = 1;
		}
		else if (c < 0x800)
		{
			bytes[0] = (char)(0xC0 | (c >> 6));
			bytes[1] = (char)(0x80 | (c & 0x3F));
			length = 2;
		}
		else
		{
			bytes[0] = (char)(0xE0 | (c >> 12));
			bytes[1] = (char)(0x80 | ((c >> 6) & 0x3F));
			bytes[2] = (char)(0x80 | (c & 0x3F));
			length = 3;
		}
		if (used + length >= size)
			break;
		memcpy(text + used, bytes, length);
		used += length;
	}
	text[used] = 0;
}

enum { NAME_TOO_LONG = -1, NAME_BAD_CHARACTER = -2 };

/* UTF-8 text as a profile's name (up to 11 characters, as upstream's new profile: the 12th is its end); the
characters' count, NAME_BAD_CHARACTER for one a name can't hold (a control character or tab, a character outside
UCS-2: 4-byte UTF-8, a surrogate, text that is not UTF-8), else NAME_TOO_LONG for more than 11 */
static short name_from_utf8(const char *text, wchar_t *name)
{
	const unsigned char *cursor = (const unsigned char *)text;
	short count = 0;

	while (*cursor)
	{
		unsigned int c;

		if (cursor[0] < 0x80)
			c = *cursor++;
		else if ((cursor[0] & 0xE0) == 0xC0 && (cursor[1] & 0xC0) == 0x80)
		{
			c = ((cursor[0] & 0x1Fu) << 6) | (cursor[1] & 0x3Fu);
			cursor += 2;
			if (c < 0x80)
				return NAME_BAD_CHARACTER;
		}
		else if ((cursor[0] & 0xF0) == 0xE0 && (cursor[1] & 0xC0) == 0x80 && (cursor[2] & 0xC0) == 0x80)
		{
			c = ((cursor[0] & 0x0Fu) << 12) | ((cursor[1] & 0x3Fu) << 6) | (cursor[2] & 0x3Fu);
			cursor += 3;
			if (c < 0x800 || (c >= 0xD800 && c <= 0xDFFF))
				return NAME_BAD_CHARACTER;
		}
		else
			return NAME_BAD_CHARACTER;
		/* (C0 and C1 control characters, tab and delete among them) */
		if (c < 0x20 || (c >= 0x7F && c <= 0x9F))
			return NAME_BAD_CHARACTER;
		if (count >= MAXIMUM_PLAYER_PROFILE_NAME_LENGTH - 1)
			return NAME_TOO_LONG;
		name[count++] = (wchar_t)c;
	}
	name[count] = 0;
	return count;
}

/* the profile's colour as the game draws it (white for none: player_profile_get_rgb_color clamps it), 0xRRGGBBAA */
static unsigned int color_rgba(short color_index)
{
	real_argb_color argb = player_profile_get_argb_color(color_index);

	return ((unsigned int)(argb.rgb.red * 255.0f + 0.5f) << 24) | ((unsigned int)(argb.rgb.green * 255.0f + 0.5f) << 16) |
		((unsigned int)(argb.rgb.blue * 255.0f + 0.5f) << 8) | 0xFFu;
}

/* the player upstream's one profile edit is held by (its buffer open and that player's profile edit screen up:
menu_functions.c's profile_edit_held_by), NONE when nobody's */
static short upstream_edit_holder(void)
{
	short player;

	if (!player_ui_get_edit_player_profile())
		return NONE;
	for (player = 0; player < LOCAL_PLAYERS; player++)
	{
		if (ui_widget_port_local_player_screen_in(player, "\\player_profile_edit\\"))
			return player;
	}
	return NONE;
}

static int local_player_valid(short local_player)
{
	return local_player >= 0 && local_player < LOCAL_PLAYERS;
}

int ae_profile_is_guest(short local_player)
{
	return local_player_valid(local_player) && guests[local_player] &&
		player_ui_get_active_player_profile_index(local_player) == NONE;
}

/* ---------- the layouts' numbers (0.5.0)

Every profile of a save folder this build has not seen (no mark) has its layout moved to this build's numbers once
(ae_layout_numbers.h), but only when the folder is Content Evolved's (its build-152 numbers the layouts differently; the
shared save folder is OpenCE's too, whose numbers this build keeps): the first time
the menus look at the profiles, before any is changed, its copy in the game too; a file in the save folder marks it
done. */
void ae_profiles_layouts_move(void)
{
	/* (the mark: the Xbox's z: drive, a folder of the save folder, as ae_gametype_audit.c's file) */
	static char const mark[] = "z:\\ae_layouts_050.txt";
	static boolean done;
	long indices[AE_PROFILES_MAXIMUM];
	word found = AE_PROFILES_MAXIMUM;
	word index;
	int moved = 0;
	boolean ce152_folder = FALSE;
	FILE *file;

	if (done)
		return;
	done = TRUE;
	if ((file = fopen(mark, "r")) != NULL)
	{
		fclose(file);
		return;
	}
	/* (the mark first: a folder where it can't be written is never moved, rather than moved again each start) */
	if ((file = fopen(mark, "w")) == NULL)
	{
		platform_log("ae profiles: layouts: can't write %s: the profiles' layouts are not moved", mark);
		return;
	}
	player_profiles_enumerate_available_to_local_player_index(NONE, &found, indices, FALSE);
	/* (Content Evolved's folder: a profile with a layout only its build saves, or a records file only its build writes
	beside a profile: Firefight's or the campaign score's) */
	for (index = 0; index < found && !ce152_folder; index++)
	{
		struct player_profile profile;
		char directory[256], path[300];
		static char const *const files[] = { "firefight_records.txt", "campaign_records.txt" };
		int file_index;

		if (!TEST_FLAG(indices[index], _saved_game_file_index_valid_bit) || !player_profile_get(indices[index], &profile))
			continue;
		if (ae_layout_is_ce152_only(profile.controller_settings.button_preset))
			ce152_folder = TRUE;
		if (!player_profile_get_enclosing_directory_path(indices[index], directory) || !directory[0])
			continue;
		for (file_index = 0; file_index < 2 && !ce152_folder; file_index++)
		{
			FILE *records;

			snprintf(path, sizeof(path), "%s%s", directory, files[file_index]);
			if ((records = fopen(path, "r")) != NULL)
			{
				fclose(records);
				ce152_folder = TRUE;
			}
		}
	}
	platform_log("ae profiles: layouts: folder is %s", ce152_folder ? "Content Evolved's" : "OpenCE's or new (numbers kept)");
	for (index = 0; index < found; index++)
	{
		struct player_profile profile;
		short player;
		int layout;

		if (!TEST_FLAG(indices[index], _saved_game_file_index_valid_bit) || !player_profile_get(indices[index], &profile))
			continue;
		layout = ae_layout_number_for_unmarked(profile.controller_settings.button_preset, ce152_folder);
		if (layout == profile.controller_settings.button_preset)
			continue;
		platform_log("ae profiles: layouts: profile %08lX's layout %d is %d now", (unsigned long)indices[index],
			profile.controller_settings.button_preset, layout);
		profile.controller_settings.button_preset = (byte)layout;
		player_profile_save(indices[index], &profile);
		profiles_changed();
		for (player = 0; player < LOCAL_PLAYERS; player++)
		{
			if (player_ui_get_active_player_profile_index(player) == indices[index])
			{
				struct player_profile active;

				player_ui_get_active_player_profile(player, &active);
				active.controller_settings.button_preset = (byte)layout;
				player_ui_set_active_player_profile(player, indices[index], &active);
			}
		}
		moved++;
	}
	fprintf(file, "Arena Evolved moved this folder's profiles' button layouts to its numbers (%d moved).\n", moved);
	fclose(file);
	platform_log("ae profiles: layouts: %d of %u profiles moved to 0.5.0's numbers", moved, (unsigned)found);
}

static void rename_test(void);

/* (0.8.2) the list as last read from disk (ae_profiles_cache_rules.h): the menus ask for it every frame */
static struct
{
	struct ae_profile_summary items[AE_PROFILES_MAXIMUM];
	short count;
	int valid;
	unsigned long built_at;
} profiles_cache;

/* a profile was made, renamed, deleted or saved here: the next list is read from disk */
static void profiles_changed(void)
{
	profiles_cache.valid = 0;
}

struct ae_result ae_profiles_list(struct ae_profile_summary *profiles, short maximum, short *count)
{
	rename_test();
	long indices[AE_PROFILES_MAXIMUM];
	word found = AE_PROFILES_MAXIMUM;
	word index;
	unsigned long now = system_milliseconds();

	if (count)
		*count = 0;
	if (!profiles || !count || maximum < 0)
		return failed("list", AE_STR_ERR_PROFILE);
	if (maximum > AE_PROFILES_MAXIMUM)
		maximum = AE_PROFILES_MAXIMUM;
	if (ae_profiles_cache_fresh(profiles_cache.valid, now, profiles_cache.built_at, AE_PROFILES_CACHE_MS))
	{
		*count = profiles_cache.count < maximum ? profiles_cache.count : maximum;
		memcpy(profiles, profiles_cache.items, sizeof(profiles[0]) * (size_t)*count);
		return succeeded();
	}
	ae_profiles_layouts_move();
	player_profiles_enumerate_available_to_local_player_index(NONE, &found, indices, FALSE);
	profiles_cache.count = 0;
	for (index = 0; index < found && profiles_cache.count < AE_PROFILES_MAXIMUM; index++)
	{
		struct player_profile profile;
		struct ae_profile_summary *summary = &profiles_cache.items[profiles_cache.count];

		/* (menu_functions.c profile_list_read: only the valid ones) */
		if (!TEST_FLAG(indices[index], _saved_game_file_index_valid_bit) || !player_profile_get(indices[index], &profile))
			continue;
		memset(summary, 0, sizeof(*summary));
		summary->index = (int)(unsigned int)indices[index];
		name_to_utf8(profile.player_name, summary->name, sizeof(summary->name));
		summary->color = color_rgba(profile.primary_color_index);
		summary->layout = profile.controller_settings.button_preset;
		profiles_cache.count++;
	}
	profiles_cache.valid = 1;
	profiles_cache.built_at = now;
	*count = profiles_cache.count < maximum ? profiles_cache.count : maximum;
	memcpy(profiles, profiles_cache.items, sizeof(profiles[0]) * (size_t)*count);
	return succeeded();
}

struct ae_result ae_profile_switch(short local_player, int profile_index)
{
	struct player_profile profile;
	long index = file_index(profile_index);

	if (!local_player_valid(local_player))
		return failed("switch", AE_STR_ERR_PROFILE);
	if (!main_menu_is_active())
		return failed("switch", AE_STR_ERR_IN_GAME);
	if (index == NONE || saved_game_file_get_type(index) != _saved_game_file_type_player_profile ||
		!TEST_FLAG(index, _saved_game_file_index_valid_bit) || !player_profile_get(index, &profile))
	{
		return failed("switch", AE_STR_ERR_PROFILE);
	}
	player_ui_set_active_player_profile(local_player, index, &profile);
	guests[local_player] = FALSE;
	if (local_player == 0)
		player_ui_remember_player1_profile(TRUE);
	platform_log("ae profiles: player %d uses %08X", local_player + 1, (unsigned int)profile_index);
	return succeeded();
}

/* a name as a profile's: the spaces around it dropped, 1-11 characters it can hold, not another profile's (except_index,
a profile's own: -1 for none; the save folders are named by the exact name, so "Bob" and "bob" are two); the name to use
in trimmed and wide, or the failure (logged under call) */
static boolean profile_name_checked(const char *call, const char *name, int except_index, char *trimmed,
	size_t trimmed_size, wchar_t *wide, struct ae_result *failure)
{
	struct ae_profile_summary profiles[AE_PROFILES_MAXIMUM];
	short count, index, length;

	/* (the spaces around it dropped) */
	for (name = name ? name : ""; *name == ' '; name++)
		;
	snprintf(trimmed, trimmed_size, "%s", name);
	for (length = (short)strlen(trimmed); length > 0 && trimmed[length - 1] == ' '; length--)
		trimmed[length - 1] = 0;
	if (!trimmed[0])
	{
		*failure = failed(call, AE_STR_ERR_NAME_EMPTY);
		return FALSE;
	}
	switch (name_from_utf8(trimmed, wide))
	{
	case NAME_BAD_CHARACTER: *failure = failed(call, AE_STR_ERR_NAME_CHARACTER); return FALSE;
	case NAME_TOO_LONG: *failure = failed(call, AE_STR_ERR_NAME_LONG); return FALSE;
	}
	/* (two profiles of one name: upstream's lists could not tell them apart) */
	if (ae_profiles_list(profiles, AE_PROFILES_MAXIMUM, &count).ok)
	{
		for (index = 0; index < count; index++)
		{
			if (profiles[index].index != except_index && !strcmp(profiles[index].name, trimmed))
			{
				*failure = failed(call, AE_STR_ERR_NAME_TAKEN);
				return FALSE;
			}
		}
	}
	return TRUE;
}

/* whether the lines that carry a profile's name print it (the first start's page turns it off around its calls) */
static int log_names = 1;

void ae_profiles_log_names(int on)
{
	log_names = on != 0;
}

struct ae_result ae_profile_new(const char *name, int *profile_index)
{
	wchar_t wide[MAXIMUM_PLAYER_PROFILE_NAME_LENGTH];
	char trimmed[48];
	struct ae_result failure;
	long made;

	if (profile_index)
		*profile_index = -1;
	if (!main_menu_is_active())
		return failed("new", AE_STR_ERR_IN_GAME);
	if (!profile_name_checked("new", name, -1, trimmed, sizeof(trimmed), wide, &failure))
		return failure;
	made = player_profile_new(0, wide);
	profiles_changed();
	if (made == NONE)
		return failed("new", AE_STR_ERR_PROFILE_NEW);
	if (profile_index)
		*profile_index = (int)(unsigned int)made;
	platform_log("ae profiles: new '%s' -> index %08X", log_names ? trimmed : "(name hidden)", (unsigned int)made);
	return succeeded();
}

/* a new profile's settings (player_profile.c player_profile_new's), the name "Guest n" */
static void guest_profile(short local_player, struct player_profile *profile)
{
	char name[16];
	short level;

	/* (owner 10-24: a split screen guest plays as a copy of player 1, their controls and look speed, until AE's menus
	let them choose their own; a guest of player 1, or with no player 1 profile: the game's new-profile settings) */
	memset(profile, 0, sizeof(*profile));
	if (local_player > 0 && player_ui_get_active_player_profile_index(0) != NONE)
		player_ui_get_active_player_profile(0, profile);
	else
	{
		profile->controller_settings.look_sensitivity = NEW_PROFILE_LOOK_SENSITIVITY;
		profile->controller_settings.button_preset = NEW_PROFILE_BUTTON_PRESET;
		profile->controller_settings.joystick_preset = _joystick_preset_standard;
	}
	snprintf(name, sizeof(name), ae_string(AE_STR_GUEST_NAME), local_player + 1);
	memset(profile->player_name, 0, sizeof(profile->player_name));
	name_from_utf8(name, profile->player_name);
	profile->primary_color_index = NONE;
	for (level = 0; level < NUMBER_OF_SINGLE_PLAYER_LEVELS; level++)
		profile->single_player_map_flags[level] = ALL_DIFFICULTIES;
}

struct ae_result ae_profile_guest(short local_player)
{
	struct player_profile profile;

	if (!local_player_valid(local_player))
		return failed("guest", AE_STR_ERR_PROFILE);
	if (!main_menu_is_active())
		return failed("guest", AE_STR_ERR_IN_GAME);
	guest_profile(local_player, &profile);
	player_ui_set_active_player_profile(local_player, NONE, &profile);
	guests[local_player] = TRUE;
	guest_generation[local_player]++;
	platform_log("ae profiles: player %d guest", local_player + 1);
	return succeeded();
}

struct ae_result ae_profile_guest_late(short local_player)
{
	struct player_profile profile;

	/* (a player joining the game in progress: the same guest, made while the game runs) */
	if (!local_player_valid(local_player))
		return failed("guest", AE_STR_ERR_PROFILE);
	guest_profile(local_player, &profile);
	player_ui_set_active_player_profile(local_player, NONE, &profile);
	guests[local_player] = TRUE;
	guest_generation[local_player]++;
	platform_log("ae profiles: player %d guest (joining the game in progress)", local_player + 1);
	return succeeded();
}

long ae_profile_player1_fallback(struct player_profile *profile)
{
	long index = player_ui_get_player1_last_used_profile_index();
	word count = 1;

	if (index != NONE && player_profile_get(index, profile))
		return index;
	index = NONE;
	player_profiles_enumerate_available_to_local_player_index(NONE, &count, &index, FALSE);
	if ((short)count <= 0 || index == NONE || !player_profile_get(index, profile))
		return NONE;
	return index;
}

/* (a fallback found none: not looked for again in the same frame, so a screen asking for every row it draws looks once
a frame; no longer than 250 ms either way, for a frame count that stands still) */
static struct
{
	int failed;
	unsigned int frame;
	unsigned long time;
} player1_fallback_memo;

void ae_profile_player1_ensure(void)
{
	struct player_profile profile;
	long index;
	unsigned int frame = ae_draw_frame();
	unsigned long now = system_milliseconds();

	ae_profiles_layouts_move();
	if (player_ui_get_active_player_profile_index(0) != NONE || ae_profile_is_guest(0))
		return;
	if (player1_fallback_memo.failed && player1_fallback_memo.frame == frame && now - player1_fallback_memo.time < 250)
		return;
	index = ae_profile_player1_fallback(&profile);
	player1_fallback_memo.failed = index == NONE;
	player1_fallback_memo.frame = frame;
	player1_fallback_memo.time = now;
	if (index == NONE)
		return;
	player_ui_set_active_player_profile(0, index, &profile);
	platform_log("ae profiles: player 1 had no profile: %08lX, the one used last (or the first)", (unsigned long)index);
}

/* the player's profile: its index and the game's copy of it; FALSE (the reason logged, unless call is NULL) for a
player with neither a profile nor a guest's settings */
static boolean active_profile(const char *call, short local_player, long *index, struct player_profile *profile,
	struct ae_result *failure)
{
	if (!local_player_valid(local_player))
	{
		*failure = failed(call, AE_STR_ERR_PROFILE);
		return FALSE;
	}
	/* (player 1 with none yet, in AE's menus before any game: the one CAMPAIGN would take, made player 1's, so
	that SETTINGS edits the profile the next game plays with) */
	if (local_player == 0)
		ae_profile_player1_ensure();
	*index = player_ui_get_active_player_profile_index(local_player);
	if (*index == NONE && !ae_profile_is_guest(local_player))
	{
		*failure = failed(call, AE_STR_ERR_PROFILE);
		return FALSE;
	}
	player_ui_get_active_player_profile(local_player, profile);
	return TRUE;
}

struct ae_result ae_profile_get_controls(short local_player, struct ae_profile_controls *controls)
{
	struct player_profile profile;
	struct ae_result failure;
	long index;

	/* each player's read failing, logged once until a read works: the settings screens read it for every row they
	draw, every frame (0.3.7.1: a player with no profile logged it thousands of times) */
	static boolean failing[LOCAL_PLAYERS];
	short slot = local_player >= 0 && local_player < LOCAL_PLAYERS ? local_player : 0;

	if (!controls)
		return failed("controls", AE_STR_ERR_PROFILE);
	if (!active_profile(NULL, local_player, &index, &profile, &failure))
	{
		if (!failing[slot])
			platform_log("ae profiles: controls: %s (player %d; said once until it is found)", failure.reason,
				local_player + 1);
		failing[slot] = TRUE;
		return failure;
	}
	failing[slot] = FALSE;
	controls->layout = profile.controller_settings.button_preset;
	controls->look_sensitivity = profile.controller_settings.look_sensitivity;
	controls->invert = profile.controller_settings.invert_look ? 1 : 0;
	controls->vibration = profile.controller_settings.vibration_disabled ? 0 : 1;
	controls->stick = profile.controller_settings.joystick_preset;
	controls->invert_flight = profile.controller_settings.flight_stick_aircraft_controls ? 1 : 0;
	controls->autocenter = profile.controller_settings.autocenter ? 1 : 0;
	controls->help = profile.controller_settings.ingame_help_disabled ? 0 : 1;
	return succeeded();
}

static void apply_controls(struct player_profile *profile, struct ae_profile_controls const *controls)
{
	profile->controller_settings.button_preset = (byte)controls->layout;
	profile->controller_settings.look_sensitivity = (byte)controls->look_sensitivity;
	profile->controller_settings.invert_look = controls->invert ? TRUE : FALSE;
	profile->controller_settings.vibration_disabled = controls->vibration ? FALSE : TRUE;
	profile->controller_settings.joystick_preset = (byte)controls->stick;
	profile->controller_settings.flight_stick_aircraft_controls = controls->invert_flight ? TRUE : FALSE;
	profile->controller_settings.autocenter = controls->autocenter ? TRUE : FALSE;
	profile->controller_settings.ingame_help_disabled = controls->help ? FALSE : TRUE;
}

/* the profile's file changed by change (read, changed, written: player_profile_save) and the game's copy of it, for
every local player playing with it; FALSE (the reason in failure) when upstream's edit is held or the file can't be
read */
static boolean save_profile(const char *call, long index, void (*change)(struct player_profile *, void const *),
	void const *data, struct ae_result *failure)
{
	struct player_profile profile;
	short holder = upstream_edit_holder();
	short player;

	if (holder != NONE)
	{
		failure->ok = 0;
		snprintf(failure->reason, sizeof(failure->reason), ae_string(AE_STR_ERR_PROFILE_EDITING), holder + 1);
		platform_log("ae profiles: %s: %s", call, failure->reason);
		return FALSE;
	}
	if (!player_profile_get(index, &profile))
	{
		*failure = failed(call, AE_STR_ERR_PROFILE);
		return FALSE;
	}
	change(&profile, data);
	player_profile_save(index, &profile);
	profiles_changed();
	for (player = 0; player < LOCAL_PLAYERS; player++)
	{
		if (player_ui_get_active_player_profile_index(player) == index)
		{
			struct player_profile active;

			player_ui_get_active_player_profile(player, &active);
			change(&active, data);
			player_ui_set_active_player_profile(player, index, &active);
		}
	}
	return TRUE;
}

static void change_controls(struct player_profile *profile, void const *data)
{
	apply_controls(profile, data);
}

/* (the game's copy's colour is read only when the player is added to a game, network_client_manager.c
network_game_client_add_player: a match under way keeps the colour its network player has; upstream's CHANGE COLOR
leaves the copy as it was, so its "from the next game you join" waits for the profile to be read again) */
static void change_color(struct player_profile *profile, void const *data)
{
	profile->primary_color_index = *(short const *)data;
}

struct ae_result ae_profile_set_controls(short local_player, struct ae_profile_controls const *controls)
{
	struct player_profile profile;
	struct ae_result result;
	long index;

	if (!controls || controls->layout < 0 || controls->layout >= NUMBER_OF_BUTTON_PRESETS ||
		controls->look_sensitivity < 1 || controls->look_sensitivity > NUMBER_OF_LOOK_SENSITIVITY_SETTINGS)
	{
		return failed("controls", AE_STR_ERR_SETTING);
	}
	if (!active_profile("controls", local_player, &index, &profile, &result))
		return result;
	if (index == NONE)
	{
		/* a guest: the game's copy only (player_profile_save would write nothing for NONE: not even asked) */
		apply_controls(&profile, controls);
		player_ui_set_active_player_profile(local_player, NONE, &profile);
		result = succeeded();
		snprintf(result.reason, sizeof(result.reason), "%s", ae_string(AE_STR_ERR_GUEST));
		platform_log("ae profiles: guest controls not saved");
		return result;
	}
	if (!save_profile("controls", index, change_controls, controls, &result))
		return result;
	platform_log("ae profiles: controls %d %d %d %d saved", controls->layout, controls->look_sensitivity,
		controls->invert ? 1 : 0, controls->vibration ? 1 : 0);
	return succeeded();
}

struct ae_result ae_profile_set_color(short local_player, short color)
{
	struct player_profile profile;
	struct ae_result result;
	long index;

	if (color < 0 || color >= (short)player_profile_number_of_available_primary_colors())
		return failed("colour", AE_STR_ERR_SETTING);
	if (!active_profile("colour", local_player, &index, &profile, &result))
		return result;
	if (index == NONE)
	{
		profile.primary_color_index = color;
		player_ui_set_active_player_profile(local_player, NONE, &profile);
		result = succeeded();
		snprintf(result.reason, sizeof(result.reason), "%s", ae_string(AE_STR_ERR_GUEST));
		platform_log("ae profiles: guest colour not saved");
		return result;
	}
	if (!save_profile("colour", index, change_color, &color, &result))
		return result;
	platform_log("ae profiles: colour %d saved", color);
	return succeeded();
}

/* a profile on this PC by its index (ae_profile_switch's checks) */
static boolean profile_of(const char *call, int profile_index, long *index, struct player_profile *profile,
	struct ae_result *failure)
{
	*index = file_index(profile_index);
	if (*index == NONE || saved_game_file_get_type(*index) != _saved_game_file_type_player_profile ||
		!TEST_FLAG(*index, _saved_game_file_index_valid_bit) || !player_profile_get(*index, profile))
	{
		*failure = failed(call, AE_STR_ERR_PROFILE);
		return FALSE;
	}
	return TRUE;
}

static boolean controls_valid(struct ae_profile_controls const *controls)
{
	return controls && controls->layout >= 0 && controls->layout < NUMBER_OF_BUTTON_PRESETS &&
		controls->look_sensitivity >= 1 && controls->look_sensitivity <= NUMBER_OF_LOOK_SENSITIVITY_SETTINGS;
}

struct ae_result ae_profile_read(int profile_index, struct ae_profile_controls *controls, short *color)
{
	struct player_profile profile;
	struct ae_result failure;
	long index;

	if (!profile_of("read", profile_index, &index, &profile, &failure))
		return failure;
	if (controls)
	{
		controls->layout = profile.controller_settings.button_preset;
		controls->look_sensitivity = profile.controller_settings.look_sensitivity;
		controls->invert = profile.controller_settings.invert_look ? 1 : 0;
		controls->vibration = profile.controller_settings.vibration_disabled ? 0 : 1;
		controls->stick = profile.controller_settings.joystick_preset;
		controls->invert_flight = profile.controller_settings.flight_stick_aircraft_controls ? 1 : 0;
		controls->autocenter = profile.controller_settings.autocenter ? 1 : 0;
		controls->help = profile.controller_settings.ingame_help_disabled ? 0 : 1;
	}
	if (color)
		*color = profile.primary_color_index;
	return succeeded();
}

struct ae_result ae_profile_save_controls(int profile_index, struct ae_profile_controls const *controls)
{
	struct player_profile profile;
	struct ae_result result;
	long index;

	if (!controls_valid(controls))
		return failed("controls", AE_STR_ERR_SETTING);
	if (!profile_of("controls", profile_index, &index, &profile, &result) ||
		!save_profile("controls", index, change_controls, controls, &result))
	{
		return result;
	}
	platform_log("ae profiles: %08X controls %d %d %d %d saved", (unsigned int)profile_index, controls->layout,
		controls->look_sensitivity, controls->invert ? 1 : 0, controls->vibration ? 1 : 0);
	return succeeded();
}

struct ae_result ae_profile_save_color(int profile_index, short color)
{
	struct player_profile profile;
	struct ae_result result;
	long index;

	if (color < 0 || color >= ae_profile_color_count())
		return failed("colour", AE_STR_ERR_SETTING);
	if (!profile_of("colour", profile_index, &index, &profile, &result) ||
		!save_profile("colour", index, change_color, &color, &result))
	{
		return result;
	}
	platform_log("ae profiles: %08X colour %d saved", (unsigned int)profile_index, color);
	return succeeded();
}

short ae_profile_color_count(void)
{
	return (short)player_profile_number_of_available_primary_colors();
}

unsigned int ae_profile_color_rgba(short color)
{
	return color_rgba(color);
}

struct ae_result ae_profile_delete(int profile_index)
{
	struct player_profile profile;
	struct ae_result result;
	short player;
	long index;

	if (!main_menu_is_active())
		return failed("delete", AE_STR_ERR_IN_GAME);
	if (!profile_of("delete", profile_index, &index, &profile, &result))
		return result;
	for (player = 0; player < LOCAL_PLAYERS; player++)
	{
		if (player_ui_get_active_player_profile_index(player) == index)
			return failed("delete", AE_STR_ERR_PROFILE_IN_USE);
	}
	if (upstream_edit_holder() != NONE)
		return failed("delete", AE_STR_ERR_PROFILE_IN_USE);
	player_profile_delete(index);
	profiles_changed();
	platform_log("ae profiles: %08X deleted", (unsigned int)profile_index);
	return succeeded();
}

static boolean name_same(const wchar_t *a, const wchar_t *b)
{
	short at;

	for (at = 0; at < MAXIMUM_PLAYER_PROFILE_NAME_LENGTH; at++)
	{
		if (a[at] != b[at])
			return FALSE;
		if (!a[at])
			break;
	}
	return TRUE;
}

struct ae_result ae_profile_rename(int profile_index, const char *name)
{
	struct player_profile profile, old, check;
	wchar_t wide[MAXIMUM_PLAYER_PROFILE_NAME_LENGTH];
	char trimmed[48], current[48];
	struct ae_result result;
	short player, holder;
	long index;

	if (!main_menu_is_active())
		return failed("rename", AE_STR_ERR_IN_GAME);
	if (!profile_of("rename", profile_index, &index, &profile, &result))
		return result;
	/* (a profile another local player plays with stays as it is: player 1's, the one asking, follows the new name) */
	for (player = 1; player < LOCAL_PLAYERS; player++)
	{
		if (player_ui_get_active_player_profile_index(player) == index)
			return failed("rename", AE_STR_ERR_PROFILE_IN_USE);
	}
	holder = upstream_edit_holder();
	if (holder != NONE)
	{
		result.ok = 0;
		snprintf(result.reason, sizeof(result.reason), ae_string(AE_STR_ERR_PROFILE_EDITING), holder + 1);
		platform_log("ae profiles: rename: %s", result.reason);
		return result;
	}
	if (!profile_name_checked("rename", name, profile_index, trimmed, sizeof(trimmed), wide, &result))
		return result;
	name_to_utf8(profile.player_name, current, sizeof(current));
	if (!strcmp(current, trimmed))
		return succeeded();
	/* (a settings change not written yet goes to the folder it is in now) */
	ae_player_settings_flush();
	old = profile;
	memset(profile.player_name, 0, sizeof(profile.player_name));
	name_from_utf8(trimmed, profile.player_name);
	/* (the save writes the file, and the game moves the folder to the new name when it sees the file's name differ: one
	step; what it could not do leaves the old name in the folder list, and the file is put back) */
	player_profile_save(index, &profile);
	profiles_changed();
	player_profile_wait_for_writes();
	if (!name_same(saved_game_file_get_display_name(index), profile.player_name) ||
		!player_profile_get(index, &check) || !name_same(check.player_name, profile.player_name))
	{
		player_profile_save(index, &old);
		profiles_changed();
		player_profile_wait_for_writes();
		platform_log("ae profiles: rename: '%s' to '%s' did not go through, put back", log_names ? current : "(name hidden)",
			log_names ? trimmed : "(name hidden)");
		return failed("rename", AE_STR_ERR_PROFILE_RENAME);
	}
	for (player = 0; player < LOCAL_PLAYERS; player++)
	{
		if (player_ui_get_active_player_profile_index(player) == index)
		{
			struct player_profile active;

			player_ui_get_active_player_profile(player, &active);
			memcpy(active.player_name, profile.player_name, sizeof(active.player_name));
			player_ui_set_active_player_profile(player, index, &active);
		}
	}
	player_ui_profile_moved(index);
	platform_log("ae profiles: %08X renamed '%s' -> '%s'", (unsigned int)profile_index, log_names ? current : "(name hidden)",
		log_names ? trimmed : "(name hidden)");
	return succeeded();
}

int ae_profile_guest_generation(short local_player)
{
	return local_player_valid(local_player) ? guest_generation[local_player] : 0;
}

/* ---------- the moderator key (0.7.7) */

#ifdef HALO_GAME_BROWSER
int browser_moderator_key(char *text, int size);
#endif

int ae_moderator_key_text(char *text, int size)
{
#ifdef HALO_GAME_BROWSER
	char key[80];
	int index;

	if (!text || size < 65 || !browser_moderator_key(key, (int)sizeof(key)) || strlen(key) != 64)
		return 0;
	for (index = 0; index < 64; index++)
		text[index] = key[index] >= 'A' && key[index] <= 'F' ? (char)(key[index] + 32) : key[index];
	text[64] = 0;
	return 1;
#else
	(void)text;
	(void)size;
	return 0;
#endif
}

/* HALO_PROFILE_RENAME_TEST (headless checks of the save-file code, once, at the first list at the main menu): steps split
by ";": "mk:Name" a new profile, "col:Name=N" its colour, "use:Name" player 1 plays with it, "list", "last" (player 1's last used), "Old>New" a rename
(New may be empty), each logged "ae profiles: rename test: ..." */
static int rename_test_find(const char *name)
{
	struct ae_profile_summary profiles[AE_PROFILES_MAXIMUM];
	short count, at;

	if (ae_profiles_list(profiles, AE_PROFILES_MAXIMUM, &count).ok)
	{
		for (at = 0; at < count; at++)
		{
			if (!strcmp(profiles[at].name, name))
				return profiles[at].index;
		}
	}
	return -1;
}

static void rename_test(void)
{
	static int ran;
	const char *steps = getenv("HALO_PROFILE_RENAME_TEST");
	char text[256], *step, *next;

	if (ran || !steps || !steps[0] || !main_menu_is_active())
		return;
	ran = 1;
	snprintf(text, sizeof(text), "%s", steps);
	for (step = text; step; step = next)
	{
		struct ae_result result = succeeded();
		char *arrow;

		next = strchr(step, ';');
		if (next)
			*next++ = 0;
		if (!strncmp(step, "mk:", 3))
			result = ae_profile_new(step + 3, NULL);
		else if (!strncmp(step, "col:", 4) && (arrow = strchr(step, '=')))
		{
			*arrow++ = 0;
			result = ae_profile_save_color(rename_test_find(step + 4), (short)atoi(arrow));
		}
		else if (!strncmp(step, "use:", 4))
			result = ae_profile_switch(0, rename_test_find(step + 4));
		else if (!strcmp(step, "last"))
		{
			platform_log("ae profiles: rename test: last used %08X", (unsigned int)player_ui_get_player1_last_used_profile_index());
			continue;
		}
		else if (!strcmp(step, "list"))
		{
			struct ae_profile_summary profiles[AE_PROFILES_MAXIMUM];
			short count, at;

			if (ae_profiles_list(profiles, AE_PROFILES_MAXIMUM, &count).ok)
			{
				for (at = 0; at < count; at++)
					platform_log("ae profiles: rename test: list '%s' colour %08X", profiles[at].name, profiles[at].color);
			}
			continue;
		}
		else if ((arrow = strchr(step, '>')))
		{
			*arrow++ = 0;
			result = ae_profile_rename(rename_test_find(step), arrow);
		}
		platform_log("ae profiles: rename test: '%s' %s%s%s", step, result.ok ? "ok" : "REFUSED",
			result.ok ? "" : ": ", result.ok ? "" : result.reason);
	}
}
