/* ae_xp_page_rules.c: ae_xp_page_rules.h. */

#include <stdio.h>
#include <string.h>

#include "ae_xp_page_rules.h"

float ae_xpp_ease_out(float t)
{
	t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

unsigned long ae_xpp_count_ms(int rows)
{
	return rows > 0 ? AE_XPP_HOLD_MS + (unsigned long)rows * AE_XPP_ROW_MS : 0;
}

void ae_xpp_count_at(long const *xp, int rows, unsigned long t, int end, struct ae_xpp_count *out)
{
	int index;

	memset(out, 0, sizeof(*out));
	out->row_now = -1;
	if (rows > AE_XPP_ROWS)
		rows = AE_XPP_ROWS;
	if (rows < 0)
		rows = 0;
	if (end || t >= ae_xpp_count_ms(rows))
	{
		for (index = 0; index < rows; index++)
			out->counted += xp[index];
		out->rows_done = rows;
		out->finished = 1;
		return;
	}
	if (t < AE_XPP_HOLD_MS)
		return;
	t -= AE_XPP_HOLD_MS;
	out->rows_done = (int)(t / AE_XPP_ROW_MS);
	out->row_now = out->rows_done;
	out->row_fraction = ae_xpp_ease_out((float)(t % AE_XPP_ROW_MS) / (float)AE_XPP_ROW_MS);
	for (index = 0; index < out->rows_done; index++)
		out->counted += xp[index];
	out->counted += (long)((float)xp[out->row_now] * out->row_fraction);
}

void ae_xpp_bar_split(long start_xp, long counted, long rank_start, long rank_cost, float *before, float *gain)
{
	long now = start_xp + counted, fill, was;

	*before = *gain = 0.0f;
	if (rank_cost <= 0)
	{
		*before = 1.0f;
		return;
	}
	fill = now - rank_start;
	if (fill < 0)
		fill = 0;
	if (fill > rank_cost)
		fill = rank_cost;
	/* (a rank the game passed: the XP before it was in an earlier rank, so none of this one's fill is the old part) */
	was = start_xp >= rank_start ? start_xp - rank_start : 0;
	if (was > fill)
		was = fill;
	*before = (float)was / (float)rank_cost;
	*gain = (float)(fill - was) / (float)rank_cost;
}

unsigned long ae_xpp_beat_ms(void)
{
	return AE_XPP_BEAT_GROW_MS + AE_XPP_BEAT_HOLD_MS + AE_XPP_BEAT_SHRINK_MS;
}

void ae_xpp_beat_at(unsigned long since, struct ae_xpp_beat *out)
{
	float art = ae_xpp_ease_out((float)since / (float)AE_XPP_BEAT_ART_MS);

	memset(out, 0, sizeof(*out));
	out->active = since < ae_xpp_beat_ms();
	out->art = art;
	out->scale = 1.08f - 0.08f * art;
	if (since < AE_XPP_BEAT_GROW_MS)
		out->band = ae_xpp_ease_out((float)since / (float)AE_XPP_BEAT_GROW_MS);
	else if (since < AE_XPP_BEAT_GROW_MS + AE_XPP_BEAT_HOLD_MS)
		out->band = 1.0f;
	else if (since < ae_xpp_beat_ms())
		out->band = 1.0f - ae_xpp_ease_out((float)(since - AE_XPP_BEAT_GROW_MS - AE_XPP_BEAT_HOLD_MS) / (float)AE_XPP_BEAT_SHRINK_MS);
}

int ae_xpp_beat_due(int promoted, int count_finished, int *played)
{
	if (!promoted || !count_finished || *played)
		return 0;
	*played = 1;
	return 1;
}

int ae_xpp_press(int counting)
{
	return counting ? AE_XPP_PRESS_SKIP : AE_XPP_PRESS_CONTINUE;
}

void ae_xpp_split_grade(char const *name, char *base, int size, int *grade)
{
	char const *open = strstr(name, " (Grade ");
	int n = 0;

	*grade = 0;
	if (open && sscanf(open, " (Grade %d)", &n) == 1 && n > 0)
	{
		snprintf(base, (size_t)size, "%.*s", (int)(open - name), name);
		*grade = n;
		return;
	}
	snprintf(base, (size_t)size, "%s", name);
}

int ae_xpp_ranks_passed(int before_index, int after_index)
{
	return after_index > before_index ? after_index - before_index : 0;
}

void ae_xpp_up_text(int passed, char const *from, char *out, int size)
{
	if (passed <= 0)
	{
		out[0] = 0;
		return;
	}
	snprintf(out, (size_t)size, "%d rank%s, from %s", passed, passed == 1 ? "" : "s", from);
}

void ae_xpp_meta_text(int grade, int rank, int rank_count, char *out, int size)
{
	if (grade > 0)
		snprintf(out, (size_t)size, "GRADE %d \xC2\xB7 RANK %d OF %d", grade, rank, rank_count);
	else
		snprintf(out, (size_t)size, "RANK %d OF %d", rank, rank_count);
}

void ae_xpp_number(long value, char *out, int size)
{
	char plain[24];
	int length, each, at = 0;

	snprintf(plain, sizeof(plain), "%ld", value < 0 ? -value : value);
	length = (int)strlen(plain);
	if (value < 0 && at < size - 1)
		out[at++] = '-';
	for (each = 0; each < length && at < size - 1; each++)
	{
		if (each && (length - each) % 3 == 0 && at < size - 1)
			out[at++] = ',';
		if (at < size - 1)
			out[at++] = plain[each];
	}
	out[at] = 0;
}
