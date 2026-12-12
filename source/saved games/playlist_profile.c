/*
PLAYLIST_PROFILE.C

symbols in this file:
001B1890 0020:
	_playlist_profiles_initialize (0000)
001B18B0 0060:
	_playlist_profiles_dispose (0000)
001B1910 0150:
	_playlist_profile_new (0000)
001B1A60 0030:
	_playlist_profile_delete (0000)
001B1A90 0130:
	_playlist_profile_get_from_path (0000)
001B1BC0 0040:
	_playlist_profile_get_display_name (0000)
001B1C00 0010:
	_playlist_profile_number_of_default_profiles_on_disk (0000)
001B1C10 01c0:
	_playlist_profile_create_default_profiles_on_disk (0000)
001B1DD0 0270:
	_playlist_profile_read (0000)
001B2040 0160:
	_playlist_profile_write_thread_proc@4 (0000)
001B21A0 0040:
	_playlist_profiles_enumerate_available_to_local_player_index (0000)
001B21E0 0060:
	_playlist_profile_get (0000)
001B2240 00a0:
	_playlist_profile_write (0000)
001B22E0 0050:
	_playlist_profile_save (0000)
002A89E8 003e:
	??_C@_0DO@CHOMLMPM@waiting?5for?5asynchronous?5playlis@ (0000)
002A8A28 002e:
	??_C@_0CO@NLNDKCIB@failed?5to?5open?5newly?5created?5pla@ (0000)
002A8A58 0034:
	??_C@_0DE@JJMPHFIN@failed?5to?5initialize?5newly?5creat@ (0000)
002A8A8C 0039:
	??_C@_0DJ@GIOFGNJD@playlist_profile_delete?$CI?$CJ?5failed@ (0000)
002A8AC8 0025:
	??_C@_0CF@JENNJBDB@failed?5to?5open?5playlist?5profile?5@ (0000)
002A8AF0 0020:
	??_C@_0CA@JIHEDGDA@failed?5to?5read?5playlist?5profile?$AA@ (0000)
002A8B10 0029:
	??_C@_0CJ@LCMCPKBB@checksum?5failed?5on?5playlist?5prof@ (0000)
002A8B3C 0015:
	??_C@_0BF@BJMJPDMI@full_path?5?$CG?$CG?5variant?$AA@ (0000)
002A8B54 002e:
	??_C@_0CO@ELJJEBEK@c?3?2halo?2SOURCE?2saved?5games?2playl@ (0000)
002A8B88 0064:
	??_C@_0GE@NLKIPHIJ@failed?5to?5load?5localized?5default@ (0000)
002A8BEC 003c:
	??_C@_0DM@KFHPCEIC@failed?5to?5create?5default?5playlis@ (0000)
002A8C28 000a:
	??_C@_09MBMCAFGJ@?2blam?4lst?$AA@ (0000)
002A8C34 0029:
	??_C@_0CJ@HEDEFBDK@z?3?2saved?2playlists?2default_playl@ (0000)
002A8C60 002a:
	??_C@_0CK@KIMIIBCE@failed?5to?5read?5playlist?5profile?5@ (0000)
002A8C90 0050:
	??_C@_0FA@GBEOJFIM@checksum?5failed?5on?5playlist?5prof@ (0000)
002A8CE0 003a:
	??_C@_0DK@BHBCOKFG@waiting?5for?5asynchronous?5playlis@ (0000)
002A8D1C 001b:
	??_C@_0BL@BLFKNELG@end?5playlist?5profile?5write?$AA@ (0000)
002A8D38 0029:
	??_C@_0CJ@EKFPEBOB@failed?5to?5write?5playlist?5profile@ (0000)
002A8D64 001d:
	??_C@_0BN@IJDOMGDA@begin?5playlist?5profile?5write?$AA@ (0000)
003168C8 0069:
	_playlist_profile_default_data (0000)
004D2858 0074:
	_playlist_profile_globals (0000)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "saved games/playlist_profile.h"
#include "saved games/arena_gametypes.h"
#include "ae_gametype_audit.h" /* AE hook */
#include "bungie_net/common/thread.h"
#include "cseries/errors.h"
#include "text/unicode.h"
#include "saved games/saved_game_files.h"
#include "saved games/playlist_display_name.h"
#include "tag_files/files.h"
#include "game/game_engine_playlist.h"
#include "game_modes.h" /* port: port/linux/game/game_modes.c */
#include "text/text_group.h"
#include "tag_files/tag_groups.h"
#ifdef HALO_GAME_BROWSER
#include "gametype_files.h" /* port: port/linux/game/gametype_files.c */
#endif
/* the saved game file checksum is an XDK content signature. */
#include <xtl.h>
#include "ae_gametype_block_cache.h" /* AE hook */
#include "ae_variant_ext.h" /* AE hook */
#include "ae_sensor_range_rules.h" /* port/linux/game: the layout mark and the older sensor range bits */
#include "ae_weapon_selection_block.h" /* AE hook */
#include "ae_h2_presets.h" /* AE hook */

/* ---------- constants */

enum
{
	PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE = 104,
	/* port: the PC options (struct game_variant_options) after the
	signature: a header (magic, version, size), the options, their own
	signature. Builds before them write zeros (or the stack's bytes) here,
	which do not pass. */
	PLAYLIST_PROFILE_OPTIONS_OFFSET = 0x100,
	PLAYLIST_PROFILE_OPTIONS_MAGIC = 0x4F565047, /* 'GPVO' little-endian */
	/* port: version 2 adds OpenCE's gametypes' options (game_engine.h's
	struct game_variant_options from mode on); version 1's are read too */
	PLAYLIST_PROFILE_OPTIONS_VERSION = 2,
	MAXIMUM_GAME_VARIANT_NAME_LENGTH = 12,
	NUMBER_OF_DEFAULT_PLAYLIST_PROFILES = 26,
};

enum
{
	_game_variant_is_system_default_bit = 0
};

/* ---------- macros */

/* ---------- structures */

#ifdef HALO_64BIT
/* host-only: January packed it to match its .data layout, which would
misalign the function pointers on a 64-bit host */
#else
#pragma pack(push, 1)
#endif
struct playlist_profile_data
{
	struct game_variant *(*default_variant_building_functions[
		NUMBER_OF_DEFAULT_PLAYLIST_PROFILES])(
		struct game_variant *variant);
	boolean first_time;
};
#ifndef HALO_64BIT
#pragma pack(pop)

/* port: OpenCE's gametypes follow the Xbox's (game_modes.h) */
typedef char verify_game_modes_first_default_playlist_profile[
	GAME_MODES_FIRST_DEFAULT_PLAYLIST_PROFILE == NUMBER_OF_DEFAULT_PLAYLIST_PROFILES ? 1 : -1];

typedef char verify_playlist_profile_building_functions_size[
	sizeof(((struct playlist_profile_data *)0)->
		default_variant_building_functions) == 0x68 ? 1 : -1];
typedef char verify_playlist_profile_first_time_offset[
	offsetof(struct playlist_profile_data, first_time) == 0x68 ? 1 : -1];
typedef char verify_playlist_profile_data_size[
	sizeof(struct playlist_profile_data) == 0x69 ? 1 : -1];
#endif

struct playlist_profile_write_request
{
	long playlist_profile_index;
	struct game_variant variant;
};

typedef char verify_playlist_profile_request_variant_offset[
	offsetof(struct playlist_profile_write_request, variant) == 0x4 ? 1 : -1];
typedef char verify_playlist_profile_request_size[
	sizeof(struct playlist_profile_write_request) == 0x6C ? 1 : -1];

struct playlist_profile_runtime_globals_prefix
{
	struct playlist_profile_write_request thread_input;
	struct thread_reference *thread;
	word number_of_default_profiles;
	boolean initialized;
	byte pad;
};
#ifndef HALO_64BIT

typedef char verify_playlist_profile_thread_offset[
	offsetof(struct playlist_profile_runtime_globals_prefix, thread) == 0x6C ? 1 : -1];
typedef char verify_playlist_profile_default_count_offset[
	offsetof(
		struct playlist_profile_runtime_globals_prefix,
		number_of_default_profiles) == 0x70 ? 1 : -1];
typedef char verify_playlist_profile_initialized_offset[
	offsetof(
		struct playlist_profile_runtime_globals_prefix,
		initialized) == 0x72 ? 1 : -1];
typedef char verify_playlist_profile_globals_size[
	sizeof(struct playlist_profile_runtime_globals_prefix) == 0x74 ? 1 : -1];
#endif

/* ---------- prototypes */

static void playlist_profile_create_default_profiles_on_disk(
	void);
static boolean playlist_profile_read(
	long playlist_profile_index,
	struct game_variant *variant);
static unsigned long __stdcall playlist_profile_write_thread_proc(
	void *input);
static void playlist_profile_write(
	long playlist_profile_index,
	struct game_variant *variant);
static boolean playlist_profile_read_block(
	long playlist_profile_index,
	byte *block);
static void playlist_profile_arena_block(
	byte *block);
static boolean playlist_profile_options_from_block(
	byte const *block,
	struct game_variant_options *options);
static void playlist_profile_options_to_block(
	byte *block,
	struct game_variant_options const *options);
static void playlist_profile_options_to_block_version(
	byte *block,
	struct game_variant_options const *options,
	word version);
static void playlist_profile_block_build(
	byte *block,
	struct game_variant const *variant,
	struct game_variant_options const *options);
static void playlist_profile_block_build_version(
	byte *block,
	struct game_variant const *variant,
	struct game_variant_options const *options,
	word version);

/* ---------- globals */

/* port: the options the asynchronous write writes (playlist_profile_write),
the file's own when the saver gave none */
static struct game_variant_options playlist_profile_write_options;

/* port: counts the changes of any gametype file's content (a write, an own
display name set, a delete): what a lookup by stored name caches against */
static volatile long playlist_profile_content_generation = 0;

/* port: gametype files read whole (the tests count them: a list up must not read a file a frame) */
static long playlist_profile_block_reads = 0;

static struct playlist_profile_runtime_globals_prefix playlist_profile_globals = { 0 };
static struct playlist_profile_data playlist_profile_default_data =
{
	{
		build_game_variant_slayer,
		build_game_variant_slayer_pro,
		build_game_variant_elimination,
		build_game_variant_phantoms,
		build_game_variant_endurance,
		build_game_variant_rockets,
		build_game_variant_snipers,
		build_game_variant_oddball,
		build_game_variant_reverse_tag,
		build_game_variant_accumulation,
		build_game_variant_juggernaut,
		build_game_variant_stalker,
		build_game_variant_king,
		build_game_variant_king_pro,
		build_game_variant_crazy_king,
		build_game_variant_race,
		build_game_variant_rally,
		build_game_variant_ctf,
		build_game_variant_invasion,
		build_game_variant_iron_ctf,
		build_game_variant_ctf_pro,
		build_game_variant_team_race,
		build_game_variant_team_rally,
		build_game_variant_team_oddball,
		build_game_variant_team_king,
		build_game_variant_team_slayer,
	},
	TRUE
};

#ifdef HALO_GAME_BROWSER
/* port: the port's own built-in gametypes, after the map's 26 (their names
are the port's: the map's string list has none) */
static struct
{
	struct game_variant *(*build)(struct game_variant *variant);
	wchar_t const *name;
} const playlist_profile_port_defaults[] =
{
	{ build_game_variant_bomb, L"Bomb" },
	{ build_game_variant_grifball, L"Grifball" },
	{ build_game_variant_grifball_open_pitch, L"Open Pitch" },
};
#define NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES \
	(short)(sizeof(playlist_profile_port_defaults) / sizeof(playlist_profile_port_defaults[0]))
#else
#define NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES 0
#endif

/* port: OpenCE's gametypes (game_modes.c) after the map's 26 and the port's
own (Arena Evolved: ChupathingyCE's Bomb, Grifball, Open Pitch keep 26 to
28, their places before OpenCE's gametypes came) */
#define FIRST_GAME_MODES_PLAYLIST_PROFILE \
	(NUMBER_OF_DEFAULT_PLAYLIST_PROFILES + NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES)

/* port (Arena Evolved 0.7.1): its gametypes after those (arena_gametypes.c) */
#define FIRST_ARENA_PLAYLIST_PROFILE \
	(FIRST_GAME_MODES_PLAYLIST_PROFILE + game_modes_gametype_count())

/* port: a default gametype's name: the map's string list's, else the
port's own (NULL for none) */
wchar_t const *playlist_profile_default_name(
	short profile_index,
	long string_list_index)
{
#ifdef HALO_GAME_BROWSER
	if (profile_index >= NUMBER_OF_DEFAULT_PLAYLIST_PROFILES &&
		profile_index < NUMBER_OF_DEFAULT_PLAYLIST_PROFILES + NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES)
	{
		return playlist_profile_port_defaults[profile_index - NUMBER_OF_DEFAULT_PLAYLIST_PROFILES].name;
	}
#endif
	if (profile_index >= FIRST_GAME_MODES_PLAYLIST_PROFILE &&
		profile_index < FIRST_GAME_MODES_PLAYLIST_PROFILE + game_modes_gametype_count())
	{
		return game_modes_gametype_name((short)(profile_index - FIRST_GAME_MODES_PLAYLIST_PROFILE));
	}
	if (profile_index >= FIRST_ARENA_PLAYLIST_PROFILE &&
		profile_index < FIRST_ARENA_PLAYLIST_PROFILE + arena_gametype_mode_count())
	{
		return arena_gametype_mode_name((short)(profile_index - FIRST_ARENA_PLAYLIST_PROFILE));
	}
	if (profile_index < 0 || profile_index >= NUMBER_OF_DEFAULT_PLAYLIST_PROFILES || string_list_index == NONE)
		return NULL;
	return unicode_string_list_get_string(string_list_index, profile_index);
}

/* port: a gametype file of an Arena Evolved before the Content Evolved merge (its variant's flags word has no layout
mark) kept SENSOR RANGE in bits 6-7 of the universal flags, where OpenCE's VEHICLE RIDING is now: the range moves to the
flags word and the mark is set, once (ae_sensor_range_legacy_convert). The variant's signature follows the change, so a
built-in's file still reads as the seed it is (playlist_profile_matches). OpenCE's own gametype files have no mark either:
one that has riding on and nothing else of the two bits reads as a 10 m range (stock files this build reads are not told
apart) */
static void playlist_profile_layout_convert(
	byte *block)
{
	struct game_variant variant;
	unsigned long universal_flags, variant_flags;

	csmemcpy(&variant, block, sizeof(variant));
	universal_flags = variant.universal_variant.flags;
	variant_flags = variant.flags;
	if (ae_sensor_range_legacy_convert(&universal_flags, &variant_flags))
	{
		variant.universal_variant.flags = universal_flags;
		variant.flags = (word)variant_flags;
		csmemcpy(block, &variant, sizeof(variant));
		saved_game_file_generate_checksum(
			block,
			sizeof(struct game_variant),
			(struct _XCALCSIG_SIGNATURE *)(block + sizeof(struct game_variant)));
	}
}

/* port (Arena Evolved 0.7.1): a block read from a built-in AE mode's file is that mode at the start this PC picked */
static void playlist_profile_arena_block(
	byte *block)
{
	struct game_variant const *read = (struct game_variant const *)block;
	struct game_variant variant;
	struct game_variant_options options;

	if (TEST_FLAG(read->flags, _game_variant_is_system_default_bit) &&
		(arena_gametype_start_current_build(read->human_readable_game_description, &variant, &options) ||
		arena_gametype_any_build(read->human_readable_game_description, &variant, &options))) /* AE hook */
	{
		/* (the file's flags word: its system-default bit and string index; the SENSOR RANGE bits and the layout mark
		are the build's, which the file never held: playlist_profile_write sets the word to the default bit alone) */
		variant.flags = (word)((read->flags & ~(AE_SENSOR_RANGE_MASK | AE_VARIANT_LAYOUT_MARK)) |
			(variant.flags & (AE_SENSOR_RANGE_MASK | AE_VARIANT_LAYOUT_MARK)));
		playlist_profile_block_build(block, &variant, &options);
	}
}

/* ---------- public code */

void playlist_profiles_initialize(
	void)
{
	csmemset(
		&playlist_profile_globals,
		0,
		sizeof(playlist_profile_globals));
	playlist_profile_globals.initialized = TRUE;

	return;
}

void playlist_profiles_dispose(
	void)
{
	if (playlist_profile_globals.thread)
	{
		error(
			_error_silent,
			"waiting for asynchronous playlist profile writes to finish...");
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	csmemset(
		&playlist_profile_globals,
		0,
		sizeof(playlist_profile_globals));

	return;
}

void playlist_profile_delete(
	long playlist_profile_index)
{
	playlist_profile_delete_checked(playlist_profile_index);

	return;
}

/* port: playlist_profile_delete, telling whether the file went (AE: the gametypes' move keeps its record when not) */
boolean playlist_profile_delete_checked(
	long playlist_profile_index)
{
	boolean deleted = FALSE;

	playlist_profile_content_generation++;
#ifdef HALO_GAME_BROWSER
	/* port: its game type file goes with it (gametype_files.c) */
	if (playlist_profile_index != NONE)
		gametype_files_profile_deleted(playlist_profile_index);
#endif
	if (playlist_profile_index != NONE)
		deleted = delete_enumerated_saved_game_file(playlist_profile_index);
	if (playlist_profile_index != NONE && !deleted)
	{
		error(
			_error_silent,
			"playlist_profile_delete() failed (profile index= #0x%lX)",
			playlist_profile_index);
	}

	return deleted;
}

word playlist_profile_number_of_default_profiles_on_disk(
	void)
{
	return playlist_profile_globals.number_of_default_profiles;
}

void playlist_profiles_enumerate_available_to_local_player_index(
	short local_player_index,
	word *number_of_profiles,
	long *playlist_profile_indices)
{
	if (playlist_profile_default_data.first_time == TRUE)
	{
		playlist_profile_create_default_profiles_on_disk();
		playlist_profile_default_data.first_time = FALSE;
		/* port: and the Arena Evolved gametypes, as custom ones
		(arena_gametypes.c); any written, their writes are finished and the
		files enumerated again, in the order every later start has (the
		custom gametypes first), before the gametypes are listed */
		if (arena_gametypes_seed())
		{
			playlist_profile_wait_for_write();
			saved_game_files_notify_memory_units_changed();
		}
#ifdef HALO_GAME_BROWSER
		/* port: and the player's game type files (<save root>/gametypes,
		gametype_files.c) not yet saved gametypes, or changed by hand */
		if (gametype_files_import())
		{
			playlist_profile_wait_for_write();
			saved_game_files_notify_memory_units_changed();
		}
#endif
		arena_gametypes_debug_set_display_name();
		ae_gametype_audit_write(); /* AE hook */
	}

	saved_game_files_enumerate_available_to_local_player_index(
		local_player_index,
		_saved_game_file_type_game_variant,
		number_of_profiles,
		playlist_profile_indices,
		TRUE);
	/* port: the custom gametypes in order (the Arena Evolved set, Halo 1:
	NHE's, then the player's own, each alphabetical), in the places they
	have among the built-in ones, whose order is kept */
	arena_gametypes_sort(*number_of_profiles, playlist_profile_indices);

	return;
}

long playlist_profile_new(
	short local_player_index,
	wchar_t *name)
{
	struct game_variant temporary;
	struct file_reference file;
	long playlist_profile_index = create_enumerated_saved_game_file(
		_saved_game_file_type_game_variant,
		local_player_index,
		name);

	if (playlist_profile_index != NONE)
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			byte block[SAVED_GAME_FILE_BLOCK_SIZE] = {0};
			struct game_variant variant = *build_game_variant_slayer(&temporary);

			csmemcpy(
				block,
				&variant,
				sizeof(struct game_variant));
			SET_FLAG(
				((struct game_variant *)block)->flags,
				_game_variant_is_system_default_bit,
				FALSE);
			game_engine_variant_cleanup((struct game_variant *)block);
			ustrncpy(
				(wchar_t *)block,
				name,
				MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
			((struct game_variant *)block)->human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
			saved_game_file_generate_checksum(
				block,
				PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				(XCALCSIG_SIGNATURE *)(block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE));

			if (!file_set_position(&file, 0) ||
				!file_write(&file, sizeof(block), block))
			{
				error(
					_error_silent,
					"failed to initialize newly created playlist profile");
				delete_enumerated_saved_game_file(playlist_profile_index);
				playlist_profile_index = NONE;
			}

			saved_game_file_close(&file, playlist_profile_index);
		}
		else
		{
			error(
				_error_silent,
				"failed to open newly created playlist profile");
			delete_enumerated_saved_game_file(playlist_profile_index);
			playlist_profile_index = NONE;
		}
	}

	return playlist_profile_index;
}

boolean playlist_profile_get_from_path(
	char *full_path,
	struct game_variant *variant)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	XCALCSIG_SIGNATURE checksum;
	boolean success = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		243,
		full_path && variant);

	if (file_reference_create_from_path(&file, full_path, FALSE) &&
		file_open(&file, FLAG(_permission_read_bit)))
	{
		if (file_read(&file, sizeof(block), block))
		{
			saved_game_file_generate_checksum(
				block,
				PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				&checksum);

			if (!csmemcmp(
				&checksum,
				block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				sizeof(checksum)))
			{
				csmemcpy(
					variant,
					block,
					sizeof(struct game_variant));
				success = TRUE;
			}
			else
			{
				error(
					_error_silent,
					"checksum failed on playlist profile file");
			}
		}
		else
		{
			error(
				_error_silent,
				"failed to read playlist profile");
		}

		file_close(&file);
	}
	else
	{
		error(
			_error_silent,
			"failed to open playlist profile file");
	}

	return success;
}

/* port: a saved gametype's file, read whole already, its PC options too
(the Xbox's defaults for one saved without them): a dedicated server's
file=<name> rotation entries, read from its gametypes folder by the
platform layer (port/linux/game/server_gametypes.c) */
boolean playlist_profile_get_from_data_with_options(
	byte const *data,
	unsigned long size,
	struct game_variant *variant,
	struct game_variant_options *options)
{
	XCALCSIG_SIGNATURE checksum;

	if (!data || size < SAVED_GAME_FILE_BLOCK_SIZE)
		return FALSE;
	saved_game_file_generate_checksum(data, PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE, &checksum);
	if (csmemcmp(&checksum, data + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE, sizeof(checksum)))
		return FALSE;
	csmemcpy(variant, data, sizeof(struct game_variant));
	if (!playlist_profile_options_from_block(data, options))
		game_variant_options_default(variant, options);
	return TRUE;
}

boolean playlist_profile_get_display_name(
	long playlist_profile_index,
	wchar_t *display_name)
{
	wchar_t *name = saved_game_file_get_display_name(playlist_profile_index);

	if (name)
	{
		ustrncpy(display_name, name, MAX_GAMENAME - 1);
		display_name[MAX_GAMENAME - 1] = 0;

		return TRUE;
	}

	return FALSE;
}

boolean playlist_profile_get(
	long playlist_profile_index,
	struct game_variant *variant)
{
	boolean success = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		217,
		variant);

	if (playlist_profile_index == NONE)
	{
		game_engine_playlist_next(0, 0, 4);
	}
	else
	{
		success = playlist_profile_read(playlist_profile_index, variant);
	}

	return success;
}

void playlist_profile_save(
	long playlist_profile_index,
	struct game_variant *variant)
{
	struct game_variant_options options;

	/* port: the file's PC options kept */
	if (playlist_profile_index != NONE)
	{
		playlist_profile_get_options(playlist_profile_index, &options);
		playlist_profile_save_with_options(playlist_profile_index, variant, &options);
	}

	return;
}

/* port: a gametype's PC options: the file's, else the defaults of its
variant (game_variant_options_default) */
boolean playlist_profile_get_options(
	long playlist_profile_index,
	struct game_variant_options *options)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	if (playlist_profile_index != NONE &&
		TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) &&
		playlist_profile_read_block(playlist_profile_index, block))
	{
		if (!playlist_profile_options_from_block(block, options))
			game_variant_options_default((struct game_variant *)block, options);
		return TRUE;
	}
	game_variant_options_default(NULL, options);
	return FALSE;
}

/* port: a gametype saved with its PC options */
void playlist_profile_save_with_options(
	long playlist_profile_index,
	struct game_variant *variant,
	struct game_variant_options const *options)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		305,
		variant);

	if (playlist_profile_index != NONE)
	{
		game_engine_variant_cleanup(variant);
		/* (a write still running reads the options it was given: it ends
		first) */
		if (playlist_profile_globals.thread)
		{
			while (!thread_has_exited(playlist_profile_globals.thread))
			{
			}
			dispose_thread(playlist_profile_globals.thread);
			playlist_profile_globals.thread = NULL;
		}
		playlist_profile_write_options = *options;
		playlist_profile_write(playlist_profile_index, variant);
#ifdef HALO_GAME_BROWSER
		/* port: and its game type file, the dedicated server's format
		(gametype_files.c) */
		gametype_files_profile_saved(playlist_profile_index, variant, options);
#endif
	}

	return;
}

/* port: whether a gametype's file holds exactly the block that saving this
variant with these options writes (playlist_profile_save_with_options):
arena_gametypes.c's test of a seeded gametype not changed since */
boolean playlist_profile_matches(
	long playlist_profile_index,
	struct game_variant const *variant,
	struct game_variant_options const *options)
{
	byte expected[SAVED_GAME_FILE_BLOCK_SIZE];
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	if (playlist_profile_index == NONE ||
		!TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) ||
		!playlist_profile_read_block(playlist_profile_index, block))
	{
		return FALSE;
	}
	/* (a file an older build wrote, its 'GPVO' block version 1's: as that
	build would have written it, when it could have: AE 0.3.8 and before) */
	{
		/* (the header's magic and version: playlist_profile_options_header) */
		unsigned long magic;
		word version;

		csmemcpy(&magic, block + PLAYLIST_PROFILE_OPTIONS_OFFSET, sizeof(magic));
		csmemcpy(&version, block + PLAYLIST_PROFILE_OPTIONS_OFFSET + sizeof(magic), sizeof(version));
		if (magic == PLAYLIST_PROFILE_OPTIONS_MAGIC && version == 1 &&
			playlist_profile_expected_block_version(variant, options, 1, expected))
		{
			ae_weapon_selection_block_match(expected, block); /* AE hook */
			return !csmemcmp(expected, block, sizeof(block));
		}
	}
	playlist_profile_expected_block(variant, options, expected);
	ae_weapon_selection_block_match(expected, block); /* AE hook */
	return !csmemcmp(expected, block, sizeof(block));
}

/* port: the block a save of this variant and options writes */
void playlist_profile_expected_block(
	struct game_variant const *variant,
	struct game_variant_options const *options,
	unsigned char *block)
{
	playlist_profile_expected_block_version(variant, options, PLAYLIST_PROFILE_OPTIONS_VERSION, block);
}

boolean playlist_profile_expected_block_version(
	struct game_variant const *variant,
	struct game_variant_options const *options,
	short version,
	unsigned char *block)
{
	struct game_variant saved = *variant;

	/* (version 1 holds no OpenCE gametype's options: only options whose own
	are their defaults were ever written so) */
	if (version == 1)
	{
		struct game_variant_options defaults = *options;

		game_modes_options_default(&defaults);
		if (csmemcmp(&defaults, options, sizeof(defaults)))
			return FALSE;
	}
	else if (version != PLAYLIST_PROFILE_OPTIONS_VERSION)
	{
		return FALSE;
	}
	/* (as a save cleans it up before it is written) */
	game_engine_variant_cleanup(&saved);
	playlist_profile_block_build_version(block, &saved, options, (word)version);
	return TRUE;
}

/* port: a gametype's own display name (the 'AEDN' block): TRUE, and the name
(PLAYLIST_DISPLAY_NAME_MAXIMUM_LENGTH + 1 characters at least), when its
file holds a whole one */
boolean playlist_profile_get_own_display_name(
	long playlist_profile_index,
	wchar_t *name)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	name[0] = 0;
	if (playlist_profile_index == NONE ||
		!TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) ||
		!playlist_profile_read_block(playlist_profile_index, block))
	{
		return FALSE;
	}
	return playlist_display_name_from_block(block, name);
}

/* port: the same, only when the file's variant (its first sizeof(struct game_variant) bytes) is
exactly the variant given: the one in play (a joiner's gametype of the same stored name, but other
rules, is not the host's) */
boolean playlist_profile_get_own_display_name_for_variant(
	long playlist_profile_index,
	struct game_variant const *variant,
	wchar_t *name)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	name[0] = 0;
	if (playlist_profile_index == NONE ||
		!TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) ||
		!playlist_profile_read_block(playlist_profile_index, block) ||
		csmemcmp(block, variant, sizeof(struct game_variant)))
	{
		return FALSE;
	}
	return playlist_display_name_from_block(block, name);
}

/* port: a gametype's own display name set (cut at 31 characters); empty or
NULL takes it away. Only that block of the file is written; the rest is as
it was. TRUE when written */
boolean playlist_profile_set_own_display_name(
	long playlist_profile_index,
	wchar_t const *name)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	boolean success = FALSE;

	/* (a built-in default is read-only: no display name there) */
	if (playlist_profile_index == NONE ||
		!TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) ||
		TEST_FLAG(playlist_profile_index, _saved_game_file_index_read_only_bit))
	{
		return FALSE;
	}
	playlist_profile_wait_for_write();
	if (saved_game_files_take_mutex())
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			if (file_set_position(&file, 0) && file_read(&file, sizeof(block), block))
			{
				playlist_display_name_to_block(block, name);
				success = file_set_position(&file, 0) && file_write(&file, sizeof(block), block);
			}
			saved_game_file_close(&file, playlist_profile_index);
		}
		saved_game_files_release_mutex();
	}
	playlist_profile_content_generation++;
	return success;
}

void playlist_profile_content_changed(
	void)
{
	playlist_profile_content_generation++;
}

long playlist_profile_block_reads_get(
	void)
{
	return playlist_profile_block_reads;
}

long playlist_profile_content_generation_get(
	void)
{
	return playlist_profile_content_generation;
}

/* port: the asynchronous write finished (as playlist_profile_read waits) */
void playlist_profile_wait_for_write(
	void)
{
	if (playlist_profile_globals.thread)
	{
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	return;
}

/* ---------- private code */

/* port: whether the file at path already holds exactly block; the default
variants are written only when one is missing or different, rather than
rewritten every start (slow on SD cards) */
static boolean playlist_profile_default_file_matches(
	char const *path,
	byte const *block)
{
	byte existing[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	boolean matches = FALSE;

	if (file_reference_create_from_path(&file, path, FALSE) &&
		file_exists(&file) &&
		file_open(&file, FLAG(_permission_read_bit)))
	{
		matches =
			file_get_eof(&file) == SAVED_GAME_FILE_BLOCK_SIZE &&
			file_read(&file, SAVED_GAME_FILE_BLOCK_SIZE, existing) &&
			!csmemcmp(existing, block, SAVED_GAME_FILE_BLOCK_SIZE);
		file_close(&file);
	}

	return matches;
}

static void playlist_profile_create_default_profiles_on_disk(
	void)
{
	struct game_variant temporary;
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct game_variant variant;
	struct file_reference file;
	char path[MAXIMUM_FILENAME_LENGTH+1];
	long string_list_index = tag_loaded(
		UNICODE_STRING_LIST_TAG,
		"ui\\default_multiplayer_game_setting_names");

	if (string_list_index != NONE)
	{
		long profile_index;

		/* port: then OpenCE's gametypes (game_modes.c), with their options */
		for (profile_index = 0;
			profile_index < FIRST_ARENA_PLAYLIST_PROFILE + arena_gametype_mode_count();
			profile_index++)
		{
			wchar_t const *display_name;
			boolean file_written = FALSE;
			struct game_variant_options options;
			struct ae_variant_ext ext;

			ae_variant_ext_default(&ext);
			if (profile_index >= FIRST_ARENA_PLAYLIST_PROFILE)
			{
				arena_gametype_mode_build((short)(profile_index - FIRST_ARENA_PLAYLIST_PROFILE), &variant, &options);
				variant.flags = FLAG(_game_variant_is_system_default_bit);
			}
			else if (profile_index >= FIRST_GAME_MODES_PLAYLIST_PROFILE)
			{
				game_modes_gametype((short)(profile_index - FIRST_GAME_MODES_PLAYLIST_PROFILE), &variant,
					&options, &ext);
			}
			else
#ifdef HALO_GAME_BROWSER
			if (profile_index >= NUMBER_OF_DEFAULT_PLAYLIST_PROFILES)
			{
				variant = *playlist_profile_port_defaults[profile_index - NUMBER_OF_DEFAULT_PLAYLIST_PROFILES].build(
					&temporary);
			}
			else
#endif
			variant = *playlist_profile_default_data.default_variant_building_functions[
				profile_index](&temporary);

			display_name = playlist_profile_default_name((short)profile_index, string_list_index);

			/* port: cleared, so the bytes past the checksum are the same
			every start (they were stack leftovers), and the options' place
			unless written below */
			csmemset(block, 0, sizeof(block));
			csmemcpy(
				block,
				&variant,
				sizeof(struct game_variant));
			/* port: (OpenCE's have their own short names: game_modes.c) */
			if (profile_index < FIRST_GAME_MODES_PLAYLIST_PROFILE && display_name)
			{
				ustrncpy(
					(wchar_t *)block,
					display_name,
					MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
			}
			((struct game_variant *)block)->human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
			((struct game_variant *)block)->flags |= (short)(profile_index << 8);
			saved_game_file_generate_checksum(
				block,
				PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				(XCALCSIG_SIGNATURE *)(block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE));
			if (profile_index >= FIRST_GAME_MODES_PLAYLIST_PROFILE)
			{
				playlist_profile_options_to_block(block, &options);
				/* (its take on the mode, in the gametype's side block: ae_variant_ext.h) */
				ae_variant_ext_to_block(block, &ext);
			}
			if (profile_index >= FIRST_ARENA_PLAYLIST_PROFILE) ae_h2_preset_file_block(&variant, block); /* AE hook */

			_snprintf(path, MAXIMUM_FILENAME_LENGTH, "z:\\saved\\playlists\\default_playlist\\%02d\\blam.lst", profile_index);
			path[MAXIMUM_FILENAME_LENGTH] = 0;
			if (playlist_profile_default_file_matches(path, block))
			{
				file_written = TRUE;
			}
			else
			{
				_snprintf(path, MAXIMUM_FILENAME_LENGTH, "z:\\saved\\playlists\\default_playlist\\%02d", profile_index);
				path[MAXIMUM_FILENAME_LENGTH] = 0;
				directory_create_or_delete_contents(path);
				csstrncat(path, "\\blam.lst", MAXIMUM_FILENAME_LENGTH);
				path[MAXIMUM_FILENAME_LENGTH] = 0;
			}

			if (!file_written &&
				file_reference_create_from_path(&file, path, FALSE) &&
				file_create(&file) &&
				file_open(&file, FLAG(_permission_write_bit)) &&
				file_set_position(&file, 0))
			{
				file_written = file_write(&file, sizeof(block), block);
				file_close(&file);
			}

			if (file_written == TRUE)
			{
				playlist_profile_globals.number_of_default_profiles++;
			}
			else
			{
				error(
					_error_silent,
					"failed to create default playlist profile file '%s' on disk",
					path);
			}
		}

		saved_game_files_notify_memory_units_changed();
	}
	else
	{
		error(
			_error_silent,
			"failed to load localized default variant names string list tag; no default game variants enumerated");
	}

	return;
}

static boolean playlist_profile_read(
	long playlist_profile_index,
	struct game_variant *variant)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	struct game_variant temporary;
	struct game_variant default_variant;
	XCALCSIG_SIGNATURE checksum;
	boolean success = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		396,
		variant);

	if (playlist_profile_globals.thread)
	{
		error(
			_error_silent,
			"waiting for asynchronous playlist profile io to finish...");
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	if (ae_gametype_cache_get(AE_GAMETYPE_CACHE_VARIANT, playlist_profile_index, playlist_profile_content_generation, variant, sizeof(*variant))) return TRUE; /* AE hook */
	if (TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit))
	{
		if (saved_game_files_take_mutex())
		{
			if (saved_game_file_open(&file, playlist_profile_index))
			{
				if (file_read(&file, sizeof(block), block))
				{
					saved_game_file_generate_checksum(
						block,
						PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
						&checksum);

					if (!csmemcmp(
						&checksum,
						block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
						sizeof(checksum)))
					{
						playlist_profile_arena_block(block);
						playlist_profile_layout_convert(block);
						csmemcpy(
							variant,
							block,
							sizeof(struct game_variant));
					}
					else
					{
						default_variant = *build_game_variant_slayer(&temporary);
						error(
							_error_silent,
							"checksum failed on playlist profile file, sanitizing memory resident version...");
						default_variant.flags = 0;
						ustrncpy(
							(wchar_t *)&default_variant,
							saved_game_file_get_display_name(playlist_profile_index),
							MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
						default_variant.human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
						csmemcpy(
							variant,
							&default_variant,
							sizeof(struct game_variant));
					}

					success = TRUE;
				}
				else
				{
					error(
						_error_silent,
						"failed to read playlist profile from file");
				}

				saved_game_file_close(&file, playlist_profile_index);
			}
			else
			{
				error(
					_error_silent,
					"failed to open playlist profile file");
			}

			saved_game_files_release_mutex();
		}
		else
		{
			error(
				_error_silent,
				"failed to get saved game files mutex; perhaps another operation is in progress?");
		}
	}
	else
	{
		default_variant = *build_game_variant_slayer(&temporary);
		error(
			_error_silent,
			"checksum failed on playlist profile file, sanitizing memory resident version...");
		default_variant.flags = 0;
		ustrncpy(
			(wchar_t *)&default_variant,
			saved_game_file_get_display_name(playlist_profile_index),
			MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
		default_variant.human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
		csmemcpy(
			variant,
			&default_variant,
			sizeof(struct game_variant));
		success = TRUE;
	}

	if (success) ae_gametype_cache_put(AE_GAMETYPE_CACHE_VARIANT, playlist_profile_index, playlist_profile_content_generation, variant, sizeof(*variant)); /* AE hook */
	return success;
}

static unsigned long __stdcall playlist_profile_write_thread_proc(
	void *input)
{
	struct playlist_profile_write_request *request = input;
	struct file_reference file;
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		514,
		input);

	error(
		_error_silent,
		"begin playlist profile write");

	if (saved_game_files_take_mutex())
	{
		long playlist_profile_index = request->playlist_profile_index;
		boolean failed = FALSE;
		struct game_variant *variant = &request->variant;

		if (saved_game_file_open(&file, playlist_profile_index))
		{
			/* port: the block cleared (the Xbox game wrote its stack's bytes
			after the signature), and the PC options after it */
			playlist_profile_block_build(block, variant, &playlist_profile_write_options);
			/* port: the file's own display name block (a player's own
			gametype, 'AEDN') carried over: no save drops it */
			{
				byte old_block[SAVED_GAME_FILE_BLOCK_SIZE];

				if (file_set_position(&file, 0) &&
					file_read(&file, sizeof(old_block), old_block))
				{
					playlist_display_name_carry(block, old_block);
					ae_variant_ext_carry(block, old_block); /* AE hook */
					ae_weapon_selection_block_carry(block, old_block); /* AE hook */
				}
			}

			if (!file_set_position(&file, 0) ||
				!file_write(&file, sizeof(block), block))
			{
				error(
					_error_silent,
					"failed to write playlist profile to file");
				failed = TRUE;
			}

			playlist_profile_content_generation++;
			if (saved_game_file_close(&file, playlist_profile_index) &&
				!synchronize_metadata_display_name_with_profile_name(
					playlist_profile_index,
					(wchar_t *)variant))
			{
				error(
					_error_silent,
					"metadata name may not match game display name");
			}

		}
		else
		{
			error(
				_error_silent,
				"failed to open playlist profile file");
		}

		if (failed)
		{
			delete_enumerated_saved_game_file(playlist_profile_index);
		}

		saved_game_files_release_mutex();
	}
	else
	{
		error(
			_error_silent,
			"failed to get saved game files mutex; perhaps another operation is in progress?");
	}

	error(
		_error_silent,
		"end playlist profile write");

	return 0;
}

static void playlist_profile_write(
	long playlist_profile_index,
	struct game_variant *variant)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		490,
		variant);

	if (playlist_profile_globals.thread)
	{
		error(
			_error_silent,
			"waiting for asynchronous playlist profile io to finish...");
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	playlist_profile_globals.thread_input.playlist_profile_index = playlist_profile_index;
	csmemcpy(
		&playlist_profile_globals.thread_input.variant,
		variant,
		sizeof(struct game_variant));

	create_thread(
		0,
		playlist_profile_write_thread_proc,
		&playlist_profile_globals.thread_input,
		&playlist_profile_globals.thread);

	return;
}

/* port: a gametype file's block, read whole */
static boolean playlist_profile_read_block(
	long playlist_profile_index,
	byte *block)
{
	struct file_reference file;
	boolean success = FALSE;

	if (playlist_profile_globals.thread)
	{
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}
	playlist_profile_block_reads++;
	if (ae_gametype_cache_get(AE_GAMETYPE_CACHE_BLOCK, playlist_profile_index, playlist_profile_content_generation, block, SAVED_GAME_FILE_BLOCK_SIZE)) success = TRUE; else /* AE hook */
	if (saved_game_files_take_mutex())
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			success = file_read(&file, SAVED_GAME_FILE_BLOCK_SIZE, block);
			if (success) ae_gametype_cache_put(AE_GAMETYPE_CACHE_BLOCK, playlist_profile_index, playlist_profile_content_generation, block, SAVED_GAME_FILE_BLOCK_SIZE); /* AE hook */
			saved_game_file_close(&file, playlist_profile_index);
		}
		saved_game_files_release_mutex();
	}
	if (success)
	{
		playlist_profile_arena_block(block);
		playlist_profile_layout_convert(block);
	}
	return success;
}

struct playlist_profile_options_header
{
	unsigned long magic;
	word version;
	word size;
};

static boolean playlist_profile_options_from_block(
	byte const *block,
	struct game_variant_options *options)
{
	struct playlist_profile_options_header header;
	byte const *data = block + PLAYLIST_PROFILE_OPTIONS_OFFSET;
	unsigned long size = sizeof(header) + sizeof(*options);
	XCALCSIG_SIGNATURE checksum;

	csmemcpy(&header, data, sizeof(header));
	if (header.magic != PLAYLIST_PROFILE_OPTIONS_MAGIC ||
		(!(header.version == PLAYLIST_PROFILE_OPTIONS_VERSION && header.size == sizeof(*options)) &&
		!(header.version == 1 && header.size == GAME_VARIANT_OPTIONS_V1_SIZE)))
	{
		return FALSE;
	}
	size = sizeof(header) + header.size;
	saved_game_file_generate_checksum((byte *)data, size, &checksum);
	if (csmemcmp(&checksum, data + size, sizeof(checksum)))
		return FALSE;
	/* (version 1's: none of OpenCE's gametypes, their options the defaults) */
	game_modes_options_default(options);
	csmemcpy(options, data + sizeof(header), header.size);
	game_modes_options_sanitize(options);
	options->friendly_fire = (short)PIN(options->friendly_fire, 0, NUMBER_OF_FRIENDLY_FIRE_MODES - 1);
	options->radar_players = (byte)PIN(options->radar_players, 0, NUMBER_OF_RADAR_PLAYERS - 1);
	options->loadout = (byte)PIN(options->loadout, 0, NUMBER_OF_LOADOUTS - 1);
	options->no_map_weapons = options->no_map_weapons != FALSE;
	/* (the gravity rifle, a cut weapon, and the flamethrower, once loadout
	weapons: rocket launchers, as the game makes them) */
	if (options->primary_weapon >= NUMBER_OF_AE_LOADOUT_WEAPONS) /* AE hook */
		options->primary_weapon = _loadout_weapon_rocket_launcher;
	if (options->secondary_weapon >= NUMBER_OF_AE_LOADOUT_WEAPONS) /* AE hook */
		options->secondary_weapon = _loadout_weapon_rocket_launcher;
	return TRUE;
}

static void playlist_profile_options_to_block(
	byte *block,
	struct game_variant_options const *options)
{
	playlist_profile_options_to_block_version(block, options, PLAYLIST_PROFILE_OPTIONS_VERSION);
}

/* port: (Arena Evolved) the 'GPVO' block in the version given: this build's,
or version 1 (the first GAME_VARIANT_OPTIONS_V1_SIZE bytes of the options,
as builds before OpenCE's gametypes wrote it): what a file of an older build
holds, for arena_gametypes.c's tests of a seeded gametype not changed since */
static void playlist_profile_options_to_block_version(
	byte *block,
	struct game_variant_options const *options,
	word version)
{
	struct playlist_profile_options_header header;
	byte *data = block + PLAYLIST_PROFILE_OPTIONS_OFFSET;
	word options_size = version == 1 ? GAME_VARIANT_OPTIONS_V1_SIZE : sizeof(*options);
	unsigned long size = sizeof(header) + options_size;

	header.magic = PLAYLIST_PROFILE_OPTIONS_MAGIC;
	header.version = version;
	header.size = options_size;
	csmemcpy(data, &header, sizeof(header));
	csmemcpy(data + sizeof(header), options, options_size);
	saved_game_file_generate_checksum(data, size, (XCALCSIG_SIGNATURE *)(data + size));
}

/* port: a gametype file's block as a save writes it: the variant and its
signature, zeros, and the PC options' block */
static void playlist_profile_block_build(
	byte *block,
	struct game_variant const *variant,
	struct game_variant_options const *options)
{
	playlist_profile_block_build_version(block, variant, options, PLAYLIST_PROFILE_OPTIONS_VERSION);
}

static void playlist_profile_block_build_version(
	byte *block,
	struct game_variant const *variant,
	struct game_variant_options const *options,
	word version)
{
	csmemset(block, 0, SAVED_GAME_FILE_BLOCK_SIZE);
	csmemcpy(
		block,
		variant,
		sizeof(struct game_variant));
	/* (this layout's mark: the file's sensor range is in the flags word, and bit 6 of the universal flags is riding) */
	((struct game_variant *)block)->flags |= (word)AE_VARIANT_LAYOUT_MARK;
	saved_game_file_generate_checksum(
		block,
		sizeof(struct game_variant),
		(struct _XCALCSIG_SIGNATURE *)(block + sizeof(struct game_variant)));
	playlist_profile_options_to_block_version(block, options, version);
}

/* (the display name block starts after GPVO's end: upstream's options struct growing would run
into it) */
typedef char verify_playlist_profile_options_end_before_display_name[
	PLAYLIST_PROFILE_OPTIONS_OFFSET + sizeof(struct playlist_profile_options_header) +
		sizeof(struct game_variant_options) + sizeof(XCALCSIG_SIGNATURE) <= PLAYLIST_DISPLAY_NAME_OFFSET ? 1 : -1];
typedef char verify_playlist_profile_options_fit[
	PLAYLIST_PROFILE_OPTIONS_OFFSET + sizeof(struct playlist_profile_options_header) +
		sizeof(struct game_variant_options) + sizeof(XCALCSIG_SIGNATURE) <= SAVED_GAME_FILE_BLOCK_SIZE ? 1 : -1];
