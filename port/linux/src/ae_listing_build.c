/*
AE_LISTING_BUILD.C

An Arena Evolved host's marker and version in its public listing's stamp (ae_listing_build.h).
*/

#include <stdlib.h>
#include <string.h>

#include "ae_listing_build.h"

void ae_listing_build_write(unsigned char *stamp, const char *version)
{
	int index;
	const char *cursor = version ? version : "";

	stamp[0] = 'A';
	for (index = 0; index < 3; index++)
	{
		long number = 0;

		if (*cursor >= '0' && *cursor <= '9')
		{
			number = strtol(cursor, (char **)&cursor, 10);
			if (*cursor == '.')
				cursor++;
		}
		stamp[1 + index] = (unsigned char)(number > 255 ? 255 : number);
	}
}

unsigned long ae_listing_build_find(const unsigned char *stamp)
{
	int index;

	if (!stamp)
		return 0;
	/* (1.0.0-rc14 and later: the stamp's last four bytes, after OpenCE's population format, bot count, map format and
	a modded game's mod version) */
	if (stamp[4] == 'A')
		return ae_listing_build_read(stamp + 4);
	/* (a host before network version 46: right after the kind, after the map's source, or after a modded game's mod
	version and map's source) */
	for (index = 1; index <= 3; index++)
	{
		if (stamp[index] == 'A')
			return ae_listing_build_read(stamp + index);
	}
	return 0;
}

int ae_listing_build_older_source(const unsigned char *stamp)
{
	if (!stamp)
		return -1;
	if (stamp[2] == 'A' && stamp[1] <= 3)
		return stamp[1];
	/* (1.0.0-rc13.1: its bots, or a 0, between the source and the marker) */
	if (stamp[3] == 'A' && stamp[1] <= 3)
		return stamp[1];
	if (stamp[3] == 'A' && stamp[1] > 3 && stamp[2] <= 3)
		return stamp[2];
	return -1;
}

unsigned long ae_listing_build_read(const unsigned char *stamp)
{
	if (!stamp || stamp[0] != 'A')
		return 0;
	return 1ul << 24 | (unsigned long)stamp[1] << 16 | (unsigned long)stamp[2] << 8 | stamp[3];
}
