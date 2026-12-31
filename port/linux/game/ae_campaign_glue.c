/*
AE_CAMPAIGN_GLUE.C

See ae_campaign_glue.h.
*/

#include "cseries.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"

#include "ae_campaign_glue.h"
#include "ae_companion.h"
#include "ae_dev_cmd.h"
#include "ae_dev_mode.h"
#include "ae_hint.h"
#include "ae_script_notice.h"
#include "ae_test_start.h"
#include "campaign_score.h"

void platform_log(char const *format, ...);
int config_set(char const *name, char const *value);

void ae_campaign_tick(void)
{
	/* (a campaign level has no game engine: its tick gives the companions' bodies their actors, and runs the DEV MODE
	commands waiting) */
	ae_companion_tick();
	ae_hint_tick();
	ae_script_notice_tick();
	if (ae_dev_mode_on() && !game_engine_running())
		ae_dev_cmd_tick();
}

void ae_saved_game_taken_note(void)
{
	/* (every saved game the engine takes) */
	ae_test_start_note_loaded();
}

/* ---------- DEV MODE */

static long local_player(void)
{
	return local_player_get_player_index(local_player_get_next(NONE));
}

int ae_pve_score_dev(char const *verb, char const *amount, char *text, long size)
{
	long player = local_player();

	if (!strcmp(verb, "on") || !strcmp(verb, "off"))
	{
		config_set("game.campaign_score", !strcmp(verb, "on") ? "true" : "false");
		snprintf(text, (size_t)size, "campaign_score: %s", verb);
		return 1;
	}
	if (!strcmp(verb, "status"))
	{
		if (!campaign_score_enabled())
		{
			snprintf(text, (size_t)size, "campaign_score: not on for this game (a campaign level or a Firefight game with game.campaign_score on)");
			return 1;
		}
		snprintf(text, (size_t)size, "campaign_score: on, %ld points (team %ld), %ld kills, %ld deaths, time %ld ticks",
			player != NONE ? campaign_score_player_points(player) : 0L, campaign_score_team_points(),
			player != NONE ? campaign_score_player_kills(player) : 0L,
			player != NONE ? campaign_score_player_deaths(player) : 0L, campaign_score_level_ticks());
		return 1;
	}
	if (!strcmp(verb, "reset"))
	{
		if (!campaign_score_enabled())
		{
			snprintf(text, (size_t)size, "campaign_score: reset needs a campaign level or a Firefight game with campaign_score on");
			return 0;
		}
		campaign_score_new_map();
		snprintf(text, (size_t)size, "campaign_score: reset");
		return 1;
	}
	if (!strcmp(verb, "add"))
	{
		long points = amount ? atol(amount) : 0;

		if (!campaign_score_enabled() || player == NONE || points <= 0)
		{
			snprintf(text, (size_t)size, "campaign_score: add <points> needs a campaign level or a Firefight game with campaign_score on");
			return 0;
		}
		campaign_score_award_points(player, points);
		platform_log("score: dev added %ld points to player %d", points, (int)DATUM_INDEX_TO_ABSOLUTE_INDEX(player));
		snprintf(text, (size_t)size, "campaign_score: added %ld points, now %ld", points, campaign_score_player_points(player));
		return 1;
	}
	snprintf(text, (size_t)size, "campaign_score: status | on | off | reset | add <points>");
	return 0;
}

int ae_pve_objective_reward_dev(char const *amount, char *text, long size)
{
	long player = local_player();
	long points = amount ? atol(amount) : 500;

	if (!campaign_score_enabled() || player == NONE || points <= 0)
	{
		snprintf(text, (size_t)size, "firefight objective reward: needs a Firefight game with campaign_score on");
		return 0;
	}
	campaign_score_award_points(player, points);
	platform_log("campaign score: award %ld to player %d", points, (int)DATUM_INDEX_TO_ABSOLUTE_INDEX(player));
	snprintf(text, (size_t)size, "firefight objective reward: %ld points, now %ld", points, campaign_score_player_points(player));
	return 1;
}
