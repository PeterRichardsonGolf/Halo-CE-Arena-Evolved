/*
AE_FORGE_GLUE.C

What Content Evolved's Forge (port/forge) asks of this build that it has no copy of: the account service's count of
what was made, the social chat's typing state, the classic menus' map list and the Custom Edition level titles, MCC's
own pause menus and the profile a Forge game plays. Each answers as a build with no such part: nothing made, no chat
typed, no map listed, no profile.
*/

#include <stdio.h>

#include "cseries/cseries.h"
#include "../src/port_config.h"

#include "social_creator.h"
#include "tag_multiplayer.h"

struct bitmap_data;

/* ---------- what was made (CAREER's FORGE rows: the maps saved under a new name, kept in the settings; the time is ae_forge_dev.c's) */

void social_creator_add(short field, long count)
{
	char value[24];

	if (field != _social_creator_forge_maps || count <= 0)
		return;
	snprintf(value, sizeof(value), "%ld", (long)config_integer("forge.maps_made") + count);
	config_write("forge.maps_made", value);
}

char const *const social_creator_fields[NUMBER_OF_SOCIAL_CREATOR_FIELDS] =
{
	"forge_seconds",
	"range_seconds",
	"forge_maps",
	"tag_profiles",
	"campaign_profiles",
	"multiplayer_profiles",
};

void social_creator_update(unsigned long now)
{
	(void)now;
}

void social_creator_take(struct server_json_document const *document, int account)
{
	(void)document;
	(void)account;
}

boolean social_creator_totals(long totals[NUMBER_OF_SOCIAL_CREATOR_FIELDS])
{
	(void)totals;

	return FALSE;
}

char const *social_creator_since(void)
{
	return "";
}

/* ---------- the classic menus' Custom Edition map list (this build lists them in its own screens) */

short custom_edition_maps_display_index(char const *level_name)
{
	(void)level_name;
	return NONE;
}

wchar_t *custom_edition_maps_description(short display_index)
{
	static wchar_t none[1] = { 0 };

	(void)display_index;
	return none;
}
