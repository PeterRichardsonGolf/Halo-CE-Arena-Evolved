/*
PACKED_MAPS.C

The game's side of the maps packed with zstd on the storage, which the host
packs on a thread of its own and reads unpacked (port/android/host/
host_packed_maps.c, packed_map.h): the Gameplay setting game.pack_maps, and
the maps folders as the host names them, told to it at the start and when
the setting changes (packed_maps_update, each frame); and each map the game
loads (packed_maps_map_loaded, from scenario_tags_load), with a Custom
Edition map's resource maps, which the host packs then if the setting says
so; and each map the host has packed said to the player, "<name> correctly
compressed" (in a game the HUD's message, in the menus the terminal's). Only
the guests, whose host has the thread: elsewhere this does nothing.
*/

#include "cseries.h"
#include "cache/cache_files.h"
#include "tag_files/tag_files.h"
#include "cev/custom_edition_cache.h"
#include "cache_file_formats.h"
#include "mcc_cache.h"
#include "mcc_package.h"
#include "halo_packed_maps.h"
#include "game/game.h"
#include "game/players.h"
#include "interface/hud_messaging.h"
#include "interface/terminal.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---------- prototypes */

const char *config_string(const char *name);
unsigned long config_changes(void);
void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
const char *platform_mcc_root(void);
const char *platform_data_root(void);

#if defined(HALO_ANDROID) || defined(HALO_PS5)
int host_packed_maps_configure(unsigned int mode, unsigned int maps_folder, unsigned int custom_maps_folder,
	unsigned int mcc_maps_folder, unsigned int data_root);
int host_packed_maps_loaded(unsigned int path);
int host_packed_maps_message(unsigned int text, unsigned int size);

/* ---------- globals */

static struct
{
	boolean told;
	unsigned long changes;
	int mode;
} packed_maps;

/* ---------- private */

/* game.pack_maps as the host takes it: 0 off, 1 the maps loaded, 2 all */
static int packed_maps_mode(void)
{
	char const *mode = config_string("game.pack_maps");

	if (mode && !strcmp(mode, "all"))
		return 2;
	if (mode && !strcmp(mode, "loaded"))
		return 1;
	return 0;
}

/* a map file the game read (its Xbox path), for the host to pack */
static void packed_maps_tell_loaded(char const *xbox_path)
{
	char host_path[512];

	platform_translate_path(xbox_path, host_path, sizeof(host_path));
	host_packed_maps_loaded((unsigned int)(uintptr_t)host_path);
}

/* ---------- public */

/* the host's messages for the player: in a game the first player's HUD
message (the terminal's lines show in the menus alone, by default), in the
menus the terminal's */
static void packed_maps_messages(void)
{
	char text[128];

	while (host_packed_maps_message((unsigned int)(uintptr_t)text, sizeof(text)))
	{
		if (game_in_progress() && local_player_get_player_index(0) != NONE)
		{
			wchar_t wide[128];
			short index;

			for (index = 0; text[index] && index < (short)NUMBEROF(wide) - 1; index++)
				wide[index] = (wchar_t)(unsigned char)text[index];
			wide[index] = 0;
			hud_print_message(0, wide);
		}
		else
			terminal_printf(NULL, "%s", text);
	}
}

void packed_maps_update(void)
{
	char maps[512], custom_maps[512], mcc_maps[512];
	unsigned long changes = config_changes();
	int mode;

	if (packed_maps.mode)
		packed_maps_messages();
	if (packed_maps.told && changes == packed_maps.changes)
		return;
	packed_maps.changes = changes;
	mode = packed_maps_mode();
	if (packed_maps.told && mode == packed_maps.mode)
		return;
	packed_maps.told = TRUE;
	packed_maps.mode = mode;
	platform_translate_path(cache_files_map_directory(), maps, sizeof(maps));
	platform_translate_path(CUSTOM_EDITION_MAP_DIRECTORY, custom_maps, sizeof(custom_maps));
	snprintf(mcc_maps, sizeof(mcc_maps), "%s/mcc_maps", platform_mcc_root());
	host_packed_maps_configure((unsigned int)mode, (unsigned int)(uintptr_t)maps,
		(unsigned int)(uintptr_t)custom_maps, (unsigned int)(uintptr_t)mcc_maps,
		(unsigned int)(uintptr_t)platform_data_root());
}

void packed_maps_map_loaded(char const *scenario_name)
{
	char path[256];

	if (!packed_maps.mode || !scenario_name || !scenario_name[0])
		return;
	/* (an MCC map, and its package's resource maps, or the shared ones it
	reads: bitmaps 1, sounds 2) */
	if (mcc_level_name(scenario_name))
	{
		char mcc_path[128];
		unsigned type;

		if (mcc_package_map_path(scenario_name, mcc_path))
			packed_maps_tell_loaded(mcc_path);
		for (type = 1; type <= 2; type++)
		{
			/* (named from mcc_maps' folder: under the folder that holds it,
			as the host was told it) */
			if (mcc_package_resource_path(scenario_name, type, mcc_path) && !strncmp(mcc_path, "mcc_maps/", 9))
			{
				char host_path[512];

				snprintf(host_path, sizeof(host_path), "%s/%s", platform_mcc_root(), mcc_path);
				host_packed_maps_loaded((unsigned int)(uintptr_t)host_path);
			}
		}
		return;
	}
	if (custom_edition_level_name(scenario_name))
	{
		unsigned long needed = custom_edition_map_resource_maps_needed(scenario_name);
		short type;

		if (custom_edition_map_file_path(scenario_name, path))
			packed_maps_tell_loaded(path);
		for (type = _resource_map_bitmaps; type < NUMBER_OF_RESOURCE_MAP_TYPES; type++)
		{
			if ((needed & (1UL << type)) && custom_edition_resource_map_file_path(type, path))
				packed_maps_tell_loaded(path);
		}
		return;
	}
	snprintf(path, sizeof(path), "%s%s.map", cache_files_map_directory(), tag_name_strip_path(scenario_name));
	packed_maps_tell_loaded(path);
}
#else
void packed_maps_update(void)
{
}

void packed_maps_map_loaded(char const *scenario_name)
{
	(void)scenario_name;
}
#endif
