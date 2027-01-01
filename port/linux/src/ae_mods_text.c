/*
AE_MODS_TEXT.C

A mod's name and its lines (version, authors, folder, maps, description) for Arena Evolved's mod lists, from
port_mods.h's port_mods_info.
*/

#include "port_mods.h"

#include <stdio.h>
#include <string.h>

const char *port_mods_name(long index)
{
	struct port_mod_info info;

	return port_mods_info(index, &info) ? info.name : "";
}

/* 0 if there is no such mod */
int port_mods_details(long index, char *text, unsigned long size)
{
	struct port_mod_info info;
	size_t length;
	long map;

	if (!text || !size)
		return 0;
	text[0] = 0;
	if (!port_mods_info(index, &info))
		return 0;
	if (info.version[0])
		snprintf(text, size, "Version %s\n", info.version);
	length = strlen(text);
	if (info.authors[0])
		snprintf(text + length, size - length, "By %s\n", info.authors);
	length = strlen(text);
	snprintf(text + length, size - length, "Folder: %s\n", info.folder);
	if (info.maps)
	{
		length = strlen(text);
		snprintf(text + length, size - length, "For:");
		for (map = 0; map < info.map_count; map++)
		{
			length = strlen(text);
			snprintf(text + length, size - length, "%s %s", map ? "," : "", info.maps[map]);
		}
		length = strlen(text);
		snprintf(text + length, size - length, "\n");
	}
	length = strlen(text);
	if (info.description[0])
		snprintf(text + length, size - length, "\n%s", info.description);
	return 1;
}
