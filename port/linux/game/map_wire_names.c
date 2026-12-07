/*
MAP_WIRE_NAMES.C

Halo PC maps' names in the game's protocol (map_wire_names.h). Kept apart
from the file system, so tools/test_map_wire_names.py runs it as it is.
*/

/* ---------- headers */

#include "cseries.h"
#include "map_wire_names.h"

#include <stdio.h>
#include <string.h>

/* ---------- constants */

#define LEVEL_PREFIX "custom_maps\\"
#define LEVEL_PREFIX_LENGTH (sizeof(LEVEL_PREFIX) - 1)
/* (a level name's longest: CUSTOM_EDITION_MAXIMUM_LEVEL_NAME_LENGTH) */
#define MAXIMUM_LEVEL_NAME_LENGTH 63
#define MAXIMUM_FILE_NAME_LENGTH (MAXIMUM_LEVEL_NAME_LENGTH - LEVEL_PREFIX_LENGTH)
#define MAXIMUM_WIRE_NAME_LENGTH 127

static struct
{
	char const *folder;
	char const *ending;
} const wire_families[] =
{
	/* (the first is the one a host sends) */
	{ "maps_md\\", ".md" },
	{ "maps_pc\\", ".pc" },
};

/* Halo PC's own maps, which ChupathingyCE names custom_maps\<name> whichever
edition a host has, and matches against either edition's file */
static char const *const stock_maps[] =
{
	"beavercreek", "bloodgulch", "boardingaction", "carousel", "chillout", "damnation", "dangercanyon", "deathisland",
	"gephyrophobia", "hangemhigh", "icefields", "infinity", "longest", "prisoner", "putput", "ratrace", "sidewinder",
	"timberland", "wizard",
	"a10", "a30", "a50", "b30", "b40", "c10", "c20", "c40", "d20", "d40",
};

/* ---------- globals */

static struct
{
	char wire[MAXIMUM_WIRE_NAME_LENGTH + 1];
	char level_name[MAXIMUM_LEVEL_NAME_LENGTH + 1];
} remembered;

/* ---------- private */

static char lower(
	char c)
{
	return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

static boolean same_text(
	char const *first,
	char const *second,
	size_t length)
{
	size_t index;

	for (index = 0; index < length; index++)
	{
		if (lower(first[index]) != lower(second[index]))
			return FALSE;
	}
	return TRUE;
}

/* whether `length` characters are a map file's name both builds take: the
characters ChupathingyCE's MAP message allows (letters, digits, '_', '-',
'.', space), neither a dot nor a space at either end */
static boolean file_name_plain(
	char const *name,
	size_t length)
{
	size_t index;

	if (length == 0 || length > MAXIMUM_FILE_NAME_LENGTH || name[0] == '.' || name[0] == ' ' ||
		name[length - 1] == '.' || name[length - 1] == ' ')
	{
		return FALSE;
	}
	for (index = 0; index < length; index++)
	{
		char c = name[index];

		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
			c == '.' || c == ' '))
		{
			return FALSE;
		}
	}
	return TRUE;
}

static boolean stock_map(
	char const *name)
{
	size_t index;
	size_t length = strlen(name);

	for (index = 0; index < sizeof(stock_maps) / sizeof(stock_maps[0]); index++)
	{
		if (strlen(stock_maps[index]) == length && same_text(name, stock_maps[index], length))
			return TRUE;
	}
	return FALSE;
}

static void copy_name(
	char const *name,
	char *destination,
	long size)
{
	if (size > 0)
		snprintf(destination, (size_t)size, "%s", name ? name : "");
}

/* ---------- public */

boolean map_wire_name_from_level(
	char const *level_name,
	boolean halo_pc_map,
	char *wire,
	long size)
{
	char const *name;

	if (!level_name || !halo_pc_map || strlen(level_name) <= LEVEL_PREFIX_LENGTH ||
		!same_text(level_name, LEVEL_PREFIX, LEVEL_PREFIX_LENGTH))
	{
		copy_name(level_name, wire, size);
		return FALSE;
	}
	name = level_name + LEVEL_PREFIX_LENGTH;
	if (!file_name_plain(name, strlen(name)) || stock_map(name) ||
		size <= (long)(strlen(wire_families[0].folder) + strlen(name) + strlen(wire_families[0].ending)))
	{
		copy_name(level_name, wire, size);
		return FALSE;
	}
	snprintf(wire, (size_t)size, "%s%s%s", wire_families[0].folder, name, wire_families[0].ending);
	return TRUE;
}

boolean map_wire_name_to_level(
	char const *wire,
	char *level_name,
	long size)
{
	size_t family;
	size_t length = wire ? strlen(wire) : 0;

	for (family = 0; family < sizeof(wire_families) / sizeof(wire_families[0]); family++)
	{
		size_t folder_length = strlen(wire_families[family].folder);
		size_t ending_length = strlen(wire_families[family].ending);
		size_t file_length;

		if (length <= folder_length + ending_length || !same_text(wire, wire_families[family].folder, folder_length) ||
			!same_text(wire + length - ending_length, wire_families[family].ending, ending_length))
		{
			continue;
		}
		file_length = length - folder_length - ending_length;
		if (!file_name_plain(wire + folder_length, file_length) ||
			size <= (long)(LEVEL_PREFIX_LENGTH + file_length))
		{
			continue;
		}
		snprintf(level_name, (size_t)size, "%s%.*s", LEVEL_PREFIX, (int)file_length, wire + folder_length);
		return TRUE;
	}
	copy_name(wire, level_name, size);
	return FALSE;
}

void map_wire_name_remember(
	char const *wire,
	char const *level_name)
{
	if (!wire || !level_name || strlen(wire) > MAXIMUM_WIRE_NAME_LENGTH ||
		strlen(level_name) > MAXIMUM_LEVEL_NAME_LENGTH)
	{
		remembered.wire[0] = 0;
		remembered.level_name[0] = 0;
		return;
	}
	strcpy(remembered.wire, wire);
	strcpy(remembered.level_name, level_name);
}

void map_wire_name_for_host(
	char const *level_name,
	char *wire,
	long size)
{
	if (level_name && remembered.level_name[0] && !strcmp(level_name, remembered.level_name))
		copy_name(remembered.wire, wire, size);
	else
		copy_name(level_name, wire, size);
}
