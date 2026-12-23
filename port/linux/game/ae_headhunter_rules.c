/*
AE_HEADHUNTER_RULES.C

Headhunter's HUD rules (ae_headhunter_rules.h).
*/

#include <stdio.h>
#include <string.h>

#include "ae_headhunter_rules.h"

/* ---------- the host's lines */

/* digits at text: their value and where they end; FALSE for none, or more than a score has */
static boolean read_number(char const *text, long *value, char const **end)
{
	long number = 0;
	int digits = 0;

	while (*text >= '0' && *text <= '9' && digits < 7)
	{
		number = number * 10 + (*text++ - '0');
		digits++;
	}
	*value = number;
	*end = text;
	return (boolean)(digits > 0 && !(*text >= '0' && *text <= '9'));
}

static boolean skip(char const **text, char const *word)
{
	size_t length = strlen(word);

	if (strncmp(*text, word, length) != 0)
		return FALSE;
	*text += length;
	return TRUE;
}

/* " scored 4 skulls for Red (17/25)" from here to the line's end */
static boolean delivery_rest(char const *text, long *skulls)
{
	long number;

	if (!skip(&text, " scored ") || !read_number(text, skulls, &text) || *skulls < 1 || !skip(&text, " skull"))
		return FALSE;
	if (*skulls != 1 && !skip(&text, "s"))
		return FALSE;
	if (!skip(&text, " for Red"))
		skip(&text, " for Blue");
	if (!skip(&text, " (") || !read_number(text, &number, &text))
		return FALSE;
	if (skip(&text, "/") && !read_number(text, &number, &text))
		return FALSE;
	return (boolean)!strcmp(text, ")");
}

/* " earned a Skullamanjaro! (12 at once)" from here to the line's end */
static boolean skullamanjaro_rest(char const *text, long *skulls)
{
	return (boolean)(skip(&text, " earned a Skullamanjaro! (") && read_number(text, skulls, &text) &&
		!strcmp(text, " at once)"));
}

enum ae_hh_line ae_hh_line_read(char const *text, char name[AE_HH_NAME], long *skulls)
{
	char const *rest = text;
	long at;

	name[0] = 0;
	*skulls = 0;
	if (!text)
		return AE_HH_LINE_OTHER;
	if (!strcmp(text, "Destination moved!"))
		return AE_HH_LINE_MOVED;
	if (!strcmp(text, "Headhunter: bring the skulls of the dead to a hill"))
		return AE_HH_LINE_START;
	if (skip(&rest, "You have ") && read_number(rest, skulls, &rest) && !strcmp(rest, *skulls == 1 ? " skull" : " skulls"))
		return AE_HH_LINE_CARRIED;
	for (at = (long)strlen(text) - 1; at > 0; at--)
	{
		enum ae_hh_line line = delivery_rest(text + at, skulls) ? AE_HH_LINE_DELIVERY :
			skullamanjaro_rest(text + at, skulls) ? AE_HH_LINE_SKULLAMANJARO : AE_HH_LINE_OTHER;

		if (line == AE_HH_LINE_OTHER)
			continue;
		if (at >= AE_HH_NAME)
			break;
		memcpy(name, text, (size_t)at);
		name[at] = 0;
		return line;
	}
	*skulls = 0;
	return AE_HH_LINE_OTHER;
}

boolean ae_hh_line_wins(char const *text)
{
	char const *rest = text ? strrchr(text, '(') : NULL;
	long score, limit;

	return (boolean)(rest && read_number(rest + 1, &score, &rest) && *rest == '/' && read_number(rest + 1, &limit, &rest) &&
		limit > 0 && score >= limit);
}

/* ---------- what just happened */

void ae_hh_track_step(struct ae_hh_track *track, long now, long player, long own_score, unsigned long hills)
{
	if (!track->primed || track->player != player || now < track->last || now - track->last > AE_HH_GAP_TICKS)
	{
		boolean new_game = (boolean)(!track->primed || now < track->last);

		memset(track, 0, sizeof(*track));
		track->primed = TRUE;
		track->player = player;
		track->began = now;
		track->fresh = new_game;
		track->delivered_at = track->moved_at = -1;
		track->score = own_score;
		track->hills = hills;
	}
	if (track->told && now - track->delivered_at > AE_HH_GAP_TICKS)
		track->told = 0;
	if (own_score > track->score)
	{
		long rise = own_score - track->score;

		/* (what the line told already) */
		if (rise <= track->told)
			track->told -= rise;
		else
		{
			track->delivered = rise - track->told;
			track->delivered_at = now;
			track->told = 0;
		}
	}
	track->score = own_score;
	if (hills != track->hills && now - track->began > AE_HH_SETTLE_TICKS)
		track->moved_at = now;
	track->hills = hills;
	track->last = now;
}

void ae_hh_track_told(struct ae_hh_track *track, long now, long skulls)
{
	if (!track->primed || skulls <= 0)
		return;
	/* (the score came first: that delivery shows) */
	if (track->delivered_at >= 0 && now >= track->delivered_at && now - track->delivered_at < AE_HH_DELIVERED_TICKS / 2 &&
		track->delivered == skulls && !track->told)
		return;
	track->delivered = skulls;
	track->delivered_at = now;
	track->told = skulls;
}

static boolean showing(long at, long life, long now, long *ticks_left)
{
	if (at < 0 || now < at || now - at >= life)
		return FALSE;
	*ticks_left = life - (now - at);
	return TRUE;
}

enum ae_hh_event ae_hh_track_event(struct ae_hh_track const *track, long now, long *delivered, long *ticks_left)
{
	*delivered = 0;
	*ticks_left = 0;
	if (!track->primed)
		return AE_HH_NONE;
	if (showing(track->delivered_at, AE_HH_DELIVERED_TICKS, now, ticks_left))
	{
		*delivered = track->delivered;
		return AE_HH_DELIVERED;
	}
	if (showing(track->moved_at, AE_HH_MOVED_TICKS, now, ticks_left))
		return AE_HH_MOVED;
	if (track->fresh && showing(track->began, AE_HH_START_TICKS, now, ticks_left))
		return AE_HH_START;
	return AE_HH_NONE;
}

unsigned long ae_hh_hills_mark(long const *hill_ids, long count)
{
	unsigned long mark = (unsigned long)count;
	long i;

	for (i = 0; i < count; i++)
	{
		/* (each number mixed over all its bits: a sum of plain squares is the same for 1, 8 and 4, 7) */
		unsigned long id = (((unsigned long)hill_ids[i] & 0xFFFFUL) + 1UL) * 2654435761UL & 0xFFFFFFFFUL;

		id = (id ^ id >> 15) * 2246822519UL & 0xFFFFFFFFUL;
		mark += id ^ id >> 13;
	}
	return mark & 0xFFFFFFFFUL;
}
