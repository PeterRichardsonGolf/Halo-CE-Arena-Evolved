/*
AE_MAC_FOLDER_RULES.C

See ae_mac_folder_rules.h.
*/

#include "ae_mac_folder_rules.h"

#include <stdio.h>
#include <string.h>

#define APPLICATION_SUPPORT "/Library/Application Support/"

/* settings only Arena Evolved has (ChupathingyCE's file has no row of these names) */
static const char *const ae_only_settings[] = { "arena_menus", "arena_menus_scale", "firefight_pack" };

const char *const ae_mac_migrated_entries[AE_MAC_MIGRATED_COUNT] = { "config.toml", "saves" };

/* names under the data root that mean a folder of ChupathingyCE's */
static const struct
{
	const char *name;
	const char *folder;
} chupa_read_names[] =
{
	{ "chupa_custom_maps", "custom_maps" },
	{ "chupa_maps_ce", "maps_ce" },
	{ "chupa_maps_md", "maps_md" },
	{ "chupa_maps_pc", "maps_pc" },
};

int ae_mac_folder_paths(const char *home, char *own, size_t own_size, char *chupa, size_t chupa_size)
{
	int made_own, made_chupa;

	if (own_size)
		own[0] = 0;
	if (chupa_size)
		chupa[0] = 0;
	if (!home || !*home || !own_size || !chupa_size)
		return 0;
	made_own = snprintf(own, own_size, "%s%s%s", home, APPLICATION_SUPPORT, AE_MAC_FOLDER_NAME);
	made_chupa = snprintf(chupa, chupa_size, "%s%s%s", home, APPLICATION_SUPPORT, AE_MAC_CHUPA_FOLDER_NAME);
	if (made_own < 0 || made_chupa < 0 || (size_t)made_own >= own_size || (size_t)made_chupa >= chupa_size)
	{
		own[0] = 0;
		chupa[0] = 0;
		return 0;
	}
	return 1;
}

int ae_mac_config_written_by_ae(const char *text)
{
	size_t index;

	if (!text)
		return 0;
	for (index = 0; index < sizeof(ae_only_settings) / sizeof(ae_only_settings[0]); index++)
	{
		size_t length = strlen(ae_only_settings[index]);
		const char *line = text;

		while (line && *line)
		{
			const char *cursor = line;

			/* (the setting's line, commented out or not, at the start of its line) */
			while (*cursor == '#' || *cursor == ' ' || *cursor == '\t')
				cursor++;
			if (!strncmp(cursor, ae_only_settings[index], length))
			{
				const char *after = cursor + length;

				while (*after == ' ' || *after == '\t')
					after++;
				if (*after == '=')
					return 1;
			}
			line = strchr(line, '\n');
			if (line)
				line++;
		}
	}
	return 0;
}

int ae_mac_migration_wanted(int own_has_config, int chupa_has_config, int chupa_config_by_ae)
{
	return !own_has_config && chupa_has_config && chupa_config_by_ae;
}

int ae_mac_chupa_maps_wanted(int own_has_maps, int chupa_has_maps)
{
	return !own_has_maps && chupa_has_maps;
}

const char *ae_mac_chupa_read_name(const char *cursor, const char **rest)
{
	size_t index;

	if (!cursor)
		return NULL;
	while (*cursor == '\\' || *cursor == '/')
		cursor++;
	for (index = 0; index < sizeof(chupa_read_names) / sizeof(chupa_read_names[0]); index++)
	{
		size_t length = strlen(chupa_read_names[index].name);

		if (!strncmp(cursor, chupa_read_names[index].name, length) &&
			(!cursor[length] || cursor[length] == '\\' || cursor[length] == '/'))
		{
			if (rest)
				*rest = cursor + length;
			return chupa_read_names[index].folder;
		}
	}
	return NULL;
}
