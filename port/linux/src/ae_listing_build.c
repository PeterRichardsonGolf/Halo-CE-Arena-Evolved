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
	for (index = 1; index <= 3; index++)
	{
		if (stamp[index] == 'A')
			return ae_listing_build_read(stamp + index);
	}
	return 0;
}

unsigned long ae_listing_build_read(const unsigned char *stamp)
{
	if (!stamp || stamp[0] != 'A')
		return 0;
	return 1ul << 24 | (unsigned long)stamp[1] << 16 | (unsigned long)stamp[2] << 8 | stamp[3];
}

int ae_listing_stamp_source(unsigned char *stamp, int mod_version, int source)
{
	if (mod_version)
	{
		stamp[1] = (unsigned char)mod_version;
		stamp[2] = (unsigned char)source;
		return 3;
	}
	if (source <= 0)
		return 1;
	stamp[1] = (unsigned char)source;
	/* (OpenCE 1.1.0's bot count, which a second byte of 1 says follows (ae_listing_stamp_bots): never the marker; and the
	marker, which is no map format of its, where it reads the map's format: never the version) */
	stamp[2] = 0;
	return 3;
}

void ae_listing_stamp_bots(unsigned char *stamp, int bots, int players, int maximum)
{
	if (stamp[1] != 1 || stamp[3] != 'A')
		return;
	if (bots > maximum - players)
		bots = maximum - players;
	stamp[2] = (unsigned char)(bots < 0 ? 0 : bots == 'A' ? 'A' - 1 : bots > 255 ? 255 : bots);
}

int ae_listing_stamp_format(const unsigned char *stamp)
{
	return !ae_listing_build_find(stamp) && stamp[3] >= 1 && stamp[3] <= 3 ? stamp[3] : 0;
}
