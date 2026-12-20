/*
AE_PVE_GLUE.C

What Content Evolved's campaign score, medals, service rank and Firefight stats (ae_pve_glue.h) ask of this build
and that it has no copy of: the multiplayer score panel's numbers, the social service and
the Custom Edition level titles.
*/

#include "cseries/cseries.h"

#include "ae_pve_glue.h"
#include "ae_pve_rules.h"
#include "ae_game_side.h"
#include "community.h"
#include "social.h"
#include <stdio.h>
#include <string.h>

#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"

#include "halo_firefight.h"
#include "../src/ae_community.h"
#include "ae_hud_style.h"
#include "campaign_medals.h"

void platform_log(char const *format, ...);

/* ---------- the stats' gates (the pre-release security review reads these) */

/* a PVE game (a campaign level, co-op included, or a Firefight game): the games the campaign score, medals, rank and stats
play in. A multiplayer gametype on a campaign map is not one (ae_game_side.h; asked with no game in progress too: these
writes can come as a level loads or ends) */
static int pve_game(void)
{
	return ae_game_side_loading() == AE_SIDE_PVE;
}

int ae_pve_records_allowed(void)
{
	return ae_pve_rules_records(pve_game(), 0);
}

int ae_service_xp_allowed(void)
{
	enum ae_game_side side = ae_game_side_loading();

	return ae_pve_rules_service_xp(side == AE_SIDE_PVE, side == AE_SIDE_MP);
}

int ae_medals_allowed(void)
{
	return ae_pve_records_allowed() || ae_hud_classic_medals();
}

int ae_medals_popup_allowed(short player_index, short medal)
{
	static unsigned char said[(NUMBER_OF_CAMPAIGN_MEDALS + 7) / 8];

	if (!ae_medals_allowed())
		return 0;
	if (player_index >= 0 && medal >= 0 && medal < NUMBER_OF_CAMPAIGN_MEDALS && ae_hud_classic_medals() &&
		!(said[medal / 8] & (1u << (medal % 8))))
	{
		said[medal / 8] = (unsigned char)(said[medal / 8] | (1u << (medal % 8)));
		platform_log("hud style: content evolved medal shown: %s", campaign_medal_descriptions[medal].label);
	}
	return 1;
}

int ae_stats_upload_allowed(void)
{
	return ae_pve_rules_stats_upload(pve_game(), 0, ae_community_services_on());
}

int ae_stats_socket_allowed(void)
{
	return ae_pve_rules_stats_socket(ae_community_services_on());
}

/* update.h's update_request where no platform file has one (the Windows build's is win32_update.c's, the web build's
web_https.c's, a guest's guest_https.c's): over update_https_request, with its certificate checks, the body kept in
the caller's buffer (NUL terminated, cut to fit); the HTTP status, or 0 and why in error */
#if !defined(_WIN32) && !defined(HALO_WEB) && !defined(HALO_GUEST)
#include <stdlib.h>
#include "../src/update.h"

int update_request(const char *method, const char *url, const char *headers, const char *body, char *response,
	int response_size, char *error, int error_size)
{
	struct update_response answer;
	unsigned long copied;

	if (!response || response_size <= 0)
	{
		if (error && error_size > 0)
			snprintf(error, (size_t)error_size, "no room for the answer");
		return 0;
	}
	response[0] = 0;
	if (!update_https_request(method, url, headers, body, body ? (unsigned long)strlen(body) : 0,
		(unsigned long)response_size - 1, &answer, error, error_size))
		return 0;
	copied = answer.body_size < (unsigned long)response_size - 1 ? answer.body_size : (unsigned long)response_size - 1;
	if (answer.body)
		memcpy(response, answer.body, copied);
	response[copied] = 0;
	free(answer.body);
	return answer.status;
}
#endif

/* ---------- Custom Edition level titles */

wchar_t const *custom_edition_maps_level_title(char const *level_name)
{
	(void)level_name;

	return NULL;
}

/* ---------- Forge (port/forge, where the build has it; else no Forge session is ever on) */

#include "opence_features.h"

#if !OPENCE_ENABLE_FORGE
int g_forge_session_enabled = 0;

int forge_level_is_session(void)
{
	return 0;
}

/* whether a Forge menu is open (the game's chat leaves the keys to it) */
int forge_menu_open(void)
{
	return 0;
}

/* whether an item stays at its Forge place (game_engine.c's item purge): with no Forge, none does */
int forge_item_kept_placed(long object_index)
{
	(void)object_index;

	return 0;
}
#endif
