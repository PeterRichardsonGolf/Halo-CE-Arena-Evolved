/*
AE_HEADHUNTER_HUD.C

Headhunter on AE's HUD (ae_headhunter_hud.h). Everything comes from what a joined machine has as the host's: the skulls carried
and the scores (King's network state), the players' own scores (their statistics), the hills in play and the host's chat lines.
*/

#include <string.h>

#include "cseries/cseries.h"
#include "memory/data.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"

#include "ae_headhunter_hud.h"
#include "ae_headhunter_rules.h"
#include "ae_hud_style.h"
#include "ae_killfeed.h"
#include "ae_score_strip.h"
#include "headhunter.h"

void platform_log(char const *format, ...);
/* game_engine_king.c's (AE hooks) */
short ae_king_hill_count(void);
long ae_king_hill_id(short hill_index);

#define AE_HH_HILLS 32

static struct ae_hh_track tracks[MAXIMUM_LOCAL_PLAYERS];

/* the hills in play as one number */
static unsigned long hills_now(void)
{
	long ids[AE_HH_HILLS];
	short count = ae_king_hill_count();
	short i;

	if (count > AE_HH_HILLS)
		count = AE_HH_HILLS;
	for (i = 0; i < count; i++)
		ids[i] = ae_king_hill_id(i);
	return ae_hh_hills_mark(ids, count);
}

void ae_headhunter_hud_step(void)
{
	long now;
	short local;

	if (!game_engine || !game_engine_running() || !headhunter_enabled() || game_engine_game_over() ||
		game_engine_pregame_countdown_ticks_left() > 0)
		return;
	now = game_time_get();
	for (local = 0; local < MAXIMUM_LOCAL_PLAYERS; local++)
	{
		long player_index = local_player_get_player_index(local);

		if (player_index == NONE || !player_try_and_get(player_index))
			continue;
		ae_hh_track_step(&tracks[local], now, player_index,
			game_engine->get_player_score(player_index, _get_score_individual) / TICKS_PER_SECOND, hills_now());
	}
}

void ae_headhunter_hud_snapshot(long me_index, long other_index, struct ae_strip_snapshot *out)
{
	struct player_datum const *me = player_try_and_get(me_index);
	short local;

	out->hills = ae_king_hill_count();
	out->carried = headhunter_player_skulls(me_index);
	if (out->teams && me)
	{
		struct data_iterator iterator;
		struct player_datum const *player;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum const *)data_iterator_next(&iterator)) != NULL)
		{
			long skulls = player->quit_out_of_game ? 0 : headhunter_player_skulls(iterator.datum_index);

			if (player->team_index == me->team_index)
				out->carried_side_me += skulls;
			else if (player->team_index == out->other.team_index)
				out->carried_side_other += skulls;
		}
	}
	else
	{
		out->carried_side_me = out->carried;
		out->carried_side_other = other_index != NONE ? headhunter_player_skulls(other_index) : 0;
	}
	for (local = 0; local < MAXIMUM_LOCAL_PLAYERS; local++)
	{
		long left;

		if (!tracks[local].primed || tracks[local].player != me_index || local_player_get_player_index(local) != me_index)
			continue;
		switch (ae_hh_track_event(&tracks[local], game_time_get(), &out->delivered, &left))
		{
		case AE_HH_DELIVERED: out->event = _ae_skull_event_delivered; break;
		case AE_HH_MOVED: out->event = _ae_skull_event_moved; break;
		case AE_HH_START: out->event = _ae_skull_event_start; break;
		default: break;
		}
		out->event_alpha = left >= AE_HH_FADE_TICKS ? 1.0f : (real)left / (real)AE_HH_FADE_TICKS;
		break;
	}
}

/* the player the host's line names (its names are ASCII: headhunter.c's headhunter_player_name); NONE for none, or for two */
static long player_named(char const *name)
{
	struct data_iterator iterator;
	struct player_datum const *player;
	long found = NONE;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum const *)data_iterator_next(&iterator)) != NULL)
	{
		short length = 0;

		while (length < (short)NUMBEROF(player->name) && player->name[length] && name[length] &&
			player_name_character_ascii(player->name[length]) == name[length])
			length++;
		if (name[length] || (length < (short)NUMBEROF(player->name) && player->name[length]))
			continue;
		if (found != NONE)
			return NONE;
		found = iterator.datum_index;
	}
	return found;
}

boolean ae_headhunter_notice(char const *text, short *hearers)
{
	char name[AE_HH_NAME];
	long skulls, player_index = NONE;
	short feed = 0, before = *hearers, local;
	enum ae_hh_line line;

	if (!before || !game_engine_running() || !headhunter_enabled())
		return FALSE;
	line = ae_hh_line_read(text, name, &skulls);
	if (line == AE_HH_LINE_OTHER || ae_hh_line_wins(text))
		return FALSE;
	if (line == AE_HH_LINE_DELIVERY || line == AE_HH_LINE_SKULLAMANJARO)
	{
		player_index = player_named(name);
		if (player_index == NONE)
			return FALSE;
		/* (the Skullamanjaro's line follows its delivery's, whose row says it) */
		feed = ae_killfeed_delivery(player_index, skulls, (boolean)(line == AE_HH_LINE_DELIVERY));
	}
	for (local = 0; local < MAXIMUM_LOCAL_PLAYERS; local++)
	{
		boolean said;

		if (!TEST_FLAG(before, local))
			continue;
		/* (a move too: the strip is away while its player is dead, and has the hills' next move when it is back) */
		if (line == AE_HH_LINE_START || line == AE_HH_LINE_MOVED)
			said = ae_hud_style_strip();
		else if (player_index != NONE && player_index != local_player_get_player_index(local))
			said = (boolean)(TEST_FLAG(feed, local) != 0);
		else
			said = ae_score_strip_visible(local);
		if (line == AE_HH_LINE_DELIVERY && player_index == local_player_get_player_index(local))
			ae_hh_track_told(&tracks[local], game_time_get(), skulls);
		if (said)
			SET_FLAG(*hearers, local, FALSE);
	}
	return (boolean)(*hearers == 0);
}
