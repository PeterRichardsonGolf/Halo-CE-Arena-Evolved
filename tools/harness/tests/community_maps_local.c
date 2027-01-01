/*
COMMUNITY_MAPS_LOCAL.C

A map downloaded by Community Maps is accepted only as the Custom Edition map
the list named: its length, its version and its kind. (Upstream's folder scan,
which its version of this test covers too, is not the one here: this fork's map
list is custom_edition_maps.c's own.)
*/

#include "harness.h"

#define NUMBEROF(a) ((short)(sizeof(a) / sizeof((a)[0])))
#define CUSTOM_EDITION_FOLDER_SIZE 64
#define CUSTOM_EDITION_LEVEL_NAME_PREFIX "custom_maps\\"
#define CUSTOM_EDITION_MAPS_MAXIMUM 8
#define MAXIMUM_CUSTOM_EDITION_CAMPAIGNS 4
#define MAXIMUM_XBOX_LEVELS 16
#define MAXIMUM_FILENAME_LENGTH 128
#define MAXIMUM_MAP_NAME_LENGTH 51
#define MAXIMUM_DESCRIPTION_LENGTH 32
#define csstrlen(s) ((long)strlen(s))
#define csstrcasecmp strcmp
#define csstrcpy strcpy
#define csstrncpy strncpy
#define csmemset memset
#define csmemcpy memcpy
#define csprintf sprintf
#define error(...) ((void)0)

enum { _scenario_type_solo, _scenario_type_multiplayer, _scenario_type_main_menu };
struct cache_file_identity { short scenario_type, format; unsigned long file_size, checksum; };
enum { _cache_file_status_ok = 0, _cache_file_format_custom_edition_cache = 1 };
#define COMBINED_DECODED_OFFSET 0x30000000UL
struct custom_edition_file { struct cache_file_identity source; };
static struct cache_file_identity staged = { _scenario_type_multiplayer, _cache_file_format_custom_edition_cache,
	4000, 0xabcdef01 };
static short closed, refused;
#define custom_edition_file_open(file, path) ((file)->source = staged, TRUE)
#define custom_edition_file_close(file) (closed++)
#define cache_file_identify(source, result) (*(result) = *(source), refused)
#define halo_custom_edition_tag_cache() TRUE
#define custom_edition_install_present() TRUE

#include "under_test.inc"

int main(void)
{
	boolean campaign;

	CHECK(custom_edition_download_valid("stage", 4000, 0xabcdef01, &campaign), "multiplayer");
	staged.scenario_type = _scenario_type_solo;
	CHECK(custom_edition_download_valid("stage", 4000, 0xabcdef01, &campaign) && campaign, "solo");
	CHECK(!custom_edition_download_valid("stage", 4001, 0xabcdef01, &campaign), "length");
	CHECK(!custom_edition_download_valid("stage", 4000, 0xabcdef02, &campaign), "version");
	refused = 1;
	CHECK(!custom_edition_download_valid("stage", 4000, 0xabcdef01, &campaign), "refused header");
	refused = 0;
	staged.format = 0;
	CHECK(!custom_edition_download_valid("stage", 4000, 0xabcdef01, &campaign), "non-CE");
	staged.format = _cache_file_format_custom_edition_cache;
	staged.scenario_type = _scenario_type_main_menu;
	CHECK(!custom_edition_download_valid("stage", 4000, 0xabcdef01, &campaign) && closed == 7, "UI or leaked handle");
	return 0;
}
