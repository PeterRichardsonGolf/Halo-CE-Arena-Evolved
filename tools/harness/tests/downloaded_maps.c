/*
DOWNLOADED_MAPS.C (test)

The list of the maps other players' machines sent (map_share.c): a map named
there has its scripts held to the tighter rules, and moving or renaming the
file must not lift them.
*/

#include "harness.h"
#include <strings.h>
#include <unistd.h>

#define MAP_SHARE_PATH_SIZE 256
#define CUSTOM_EDITION_MAP_DIRECTORY "maps/"
#define DOWNLOADED_MAPS_FILE "downloaded_maps.txt"
#define csmemcpy memcpy
#define csstrncpy strncpy
#define csstrcasecmp strcasecmp
#define _strnicmp strncasecmp
#define error(...) ((void)0)
#define GetFileAttributesA(path) (access(path, F_OK) ? (unsigned long)-1 : 0UL)

#include "under_test.inc"

int main(void)
{
	CHECK(!downloaded_maps_listed("maps/arena.map"), "a map of the player's own is taken for a download");
	CHECK(map_share_preserve_download("maps/arena.map", "maps/Zulu/arena.map"), "the player's own map cannot be moved");
	CHECK(!downloaded_maps_listed("maps/Zulu/arena.map"), "moving the player's own map made it a download");
	CHECK(downloaded_maps_mark("maps/sent.map") && downloaded_maps_listed("maps/SENT.map"), "a download is not listed");
	CHECK(downloaded_maps_listed("maps/Zulu/sent.map"), "moving a download to a folder lifted its restrictions");
	CHECK(map_share_preserve_download("maps/sent.map", "maps/Zulu/other.map"), "a download cannot be renamed");
	CHECK(downloaded_maps_listed("maps/Zulu/other.map") && downloaded_maps_listed("maps/other.map"),
		"renaming a download, or moving it back, lifted its restrictions");
	CHECK(!downloaded_maps_listed("maps/arena.map"), "another map was listed");
	return 0;
}
