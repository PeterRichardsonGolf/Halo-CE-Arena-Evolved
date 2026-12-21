/*
AE_REPLAY_THEATER.INC

Included by network_replay_playback.c after its drawing helpers (one AE hook line there): the Theater's view of the playback's statics
(ae_replay_theater.h). The playback keeps its own controls and cameras; this reads where it is for the lines AE draws over it
(ae_theater_strip.c), and does the dev commands' controls as the buttons' own code does them.
*/

#include "../src/ae_draw.h"
#include "ae_replay_theater.h"

/* a seek's first second, and the earliest the playback has been in it: the way played is measured from there */
static long theater_seek_origin = NONE;

static void theater_why(char *why, long size, char const *text)
{
	if (why && size > 0)
		snprintf(why, (size_t)size, "%s", text);
}

/* the player's name, in capitals as plain letters */
static void theater_player_text(struct player_datum const *player, char *text)
{
	long index;

	for (index = 0; index < AE_REPLAY_PLAYER_TEXT - 1 && index < (long)NUMBEROF(player->name) && player->name[index]; index++)
	{
		wchar_t letter = player->name[index];

		if (letter >= L'a' && letter <= L'z')
			letter = (wchar_t)(letter - L'a' + L'A');
		text[index] = letter >= 32 && letter < 127 ? (char)letter : '?';
	}
	text[index] = 0;
}

int ae_replay_theater_draws(void)
{
	return playback.playing && !playback.live && !playback.explore && !playback_touch() && ae_draw_available();
}

void ae_replay_theater_read(struct ae_replay_theater_state *state)
{
	struct player_datum *player;
	boolean tracking;

	csmemset(state, 0, sizeof(*state));
	if (!network_replay_playing())
	{
		theater_seek_origin = NONE;
		return;
	}
	state->playing = TRUE;
	state->loading = playback.starting;
	if (!playback.playing)
		return;
	state->lines = ae_replay_theater_draws() && !map_pictures_hiding();
	state->position_seconds = MAX(0, game_time_get() - playback.start_tick) / TICKS_PER_SECOND;
	state->length_seconds = MAX(0, playback.end_tick - playback.start_tick) / TICKS_PER_SECOND;
	state->speed_percent = (long)(replay_speeds[playback.speed] * 100.0f + 0.5f);
	state->paused = playback.paused;
	state->hidden = playback.hidden;
	state->scores = playback.scores;
	state->ended = playback.ended != 0;
	state->cutscene = playback.cutscene;
	state->hints = config_boolean("network.replay_hints") != 0;
	state->tags_differ = playback.tags_differ && !network_tag_table_translating();
	state->view = playback.view;
	tracking = playback.view == _replay_view_free && playback.free_tracking && !playback.free_placing;
	state->tracking = tracking;
	player = playback.watched != NONE ? player_try_and_get(playback.watched) : NULL;
	/* (the free camera names the player only while it tracks them) */
	if (player && !(playback.view == _replay_view_free && !tracking))
	{
		state->player_number = DATUM_INDEX_TO_ABSOLUTE_INDEX(playback.watched) + 1;
		theater_player_text(player, state->player);
		state->smoothed = playback.view == _replay_view_eyes && playback.client &&
			!playback.recorders[DATUM_INDEX_TO_ABSOLUTE_INDEX(playback.watched)];
	}
	if (playback.skip_tick != NONE)
	{
		long target = MAX(0, playback.skip_tick - playback.start_tick);
		long now = MAX(0, game_time_get() - playback.start_tick);

		if (theater_seek_origin == NONE)
			theater_seek_origin = now;
		theater_seek_origin = MIN(theater_seek_origin, now);
		state->seeking = TRUE;
		state->seek_target_seconds = target / TICKS_PER_SECOND;
		state->seek_progress = target > theater_seek_origin ?
			PIN((real)(now - theater_seek_origin) / (real)(target - theater_seek_origin), 0.0f, 1.0f) : 1.0f;
	}
	else
		theater_seek_origin = NONE;
}

/* ---------- the dev commands' controls */

/* the playback's own checks: one that plays, and has loaded */
static boolean theater_ready(char *why, long size)
{
	if (!network_replay_playing())
		theater_why(why, size, "no replay is playing");
	else if (!playback.playing)
		theater_why(why, size, "the replay is still loading");
	else if (playback.leaving)
		theater_why(why, size, "the replay is ending");
	else
		return TRUE;
	return FALSE;
}

/* (Start's own: a skip ended where the playback is, the clock at its speed or stopped) */
int ae_replay_theater_pause(int paused, char *why, long size)
{
	unsigned long now = system_milliseconds();

	if (!theater_ready(why, size))
		return 0;
	paused = paused != 0;
	if (playback.paused == paused)
		return 1;
	if (playback.skip_tick != NONE)
		playback.speed = REPLAY_NORMAL_SPEED;
	playback.paused = paused;
	playback_seek_stop();
	playback.scores = FALSE;
	game_time_set_speed(playback.paused ? 0.0f : replay_speeds[playback.speed]);
	if (!playback.paused && playback.ended)
		playback.ended = now ? now : 1;
	return 1;
}

/* (the shoulder buttons' own: the speeds the playback has, the nearest to the one asked; the pause menu taken down) */
int ae_replay_theater_speed(long percent, char *why, long size)
{
	short index, nearest = 1;
	real asked = (real)percent / 100.0f;

	if (!theater_ready(why, size))
		return 0;
	for (index = 1; index < (short)NUMBEROF(replay_speeds); index++)
	{
		if (fabs(replay_speeds[index] - asked) < fabs(replay_speeds[nearest] - asked))
			nearest = index;
	}
	if (playback.paused && !ae_replay_theater_pause(FALSE, why, size))
		return 0;
	playback_seek_stop();
	playback.speed = nearest;
	game_time_set_speed(replay_speeds[playback.speed]);
	return 1;
}

/* (Y's own: the free and the cinematic camera placed behind the player, behind turning with them) */
int ae_replay_theater_view(int view, char *why, long size)
{
	if (!theater_ready(why, size))
		return 0;
	if (view < 0 || view >= AE_REPLAY_VIEWS)
	{
		theater_why(why, size, "no such view");
		return 0;
	}
	if (playback.cutscene)
	{
		theater_why(why, size, "a cutscene has the view");
		return 0;
	}
	playback.view = (short)view;
	if (playback.view == _replay_view_free || playback.view == _replay_view_cinematic)
		playback.free_placing = TRUE;
	if (playback.view == _replay_view_cinematic)
		playback.cinematic_distance = 1.0f;
	if (playback.view == _replay_view_behind)
	{
		playback.behind_orbiting = FALSE;
		playback.behind_zoom = 1.0f;
	}
	return 1;
}

int ae_replay_theater_eyes(char const *who, char *why, long size)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long number = who && who[0] >= '1' && who[0] <= '9' && !who[1] ? who[0] - '0' : 0;
	long found = NONE;

	if (!theater_ready(why, size))
		return 0;
	data_iterator_new(&iterator, player_data);
	while (found == NONE && (player = data_iterator_next(&iterator)) != NULL)
	{
		char name[AE_REPLAY_PLAYER_TEXT];
		char asked[AE_REPLAY_PLAYER_TEXT];
		long index;

		if (number)
		{
			if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == number - 1)
				found = iterator.datum_index;
			continue;
		}
		theater_player_text(player, name);
		for (index = 0; who && who[index] && index < AE_REPLAY_PLAYER_TEXT - 1; index++)
			asked[index] = who[index] >= 'a' && who[index] <= 'z' ? (char)(who[index] - 'a' + 'A') : who[index];
		asked[index] = 0;
		if (asked[0] && !strcmp(name, asked))
			found = iterator.datum_index;
	}
	if (found == NONE)
	{
		theater_why(why, size, "no such player in the replay");
		return 0;
	}
	playback.watched = found;
	return ae_replay_theater_view(AE_REPLAY_VIEW_EYES, why, size);
}

/* (the d-pad's own, from a second: playback_skip_to sets the target and the idle's chase puts a keyframe back when it is behind) */
int ae_replay_theater_seek(long seconds, char *why, long size)
{
	long target;

	if (!theater_ready(why, size))
		return 0;
	if (playback.paused)
	{
		theater_why(why, size, "the replay is paused");
		return 0;
	}
	playback_keyframe_collect(TRUE);
	if (!playback.keyframe_count)
	{
		theater_why(why, size, "the replay has no keyframe yet");
		return 0;
	}
	target = PIN(playback.start_tick + seconds * TICKS_PER_SECOND, playback.start_tick, playback.end_tick);
	playback_skip_to(target);
	return 1;
}

int ae_replay_theater_leave(char *why, long size)
{
	if (!network_replay_playing())
	{
		theater_why(why, size, "no replay is playing");
		return 0;
	}
	error(_error_log, "replay: left at tick %ld", game_time_get());
	playback.leaving = TRUE;
	network_game_abort();
	return 1;
}

void ae_replay_theater_status(char *text, long size)
{
	static char const *const views[AE_REPLAY_VIEWS] = { "behind", "eyes", "free camera", "cinematic" };
	struct ae_replay_theater_state state;
	long speed;

	ae_replay_theater_read(&state);
	if (!state.playing)
	{
		snprintf(text, (size_t)size, "no replay plays");
		return;
	}
	if (state.loading)
	{
		snprintf(text, (size_t)size, "the replay is loading");
		return;
	}
	speed = state.paused ? 0 : state.speed_percent;
	snprintf(text, (size_t)size, "%ld:%02ld of %ld:%02ld, %s%s%s, %s, %s%s", state.position_seconds / 60,
		state.position_seconds % 60, state.length_seconds / 60, state.length_seconds % 60, views[state.view],
		state.player_number ? " " : "", state.player_number ? state.player : "",
		speed ? (speed == 100 ? "1x" : speed < 100 ? "slow" : "fast") : "paused",
		state.seeking ? "seeking" : "not seeking", state.ended ? ", over" : "");
}
