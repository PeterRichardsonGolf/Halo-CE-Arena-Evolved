/* ae_pve_career_rules.c: ae_pve_career_rules.h. */

#include <stdio.h>
#include <string.h>

#include "ae_pve_career_rules.h"

int ae_section_step(int current, int count, int direction)
{
	if (count <= 1)
		return 0;
	if (current < 0)
		current = 0;
	if (current >= count)
		current = count - 1;
	return (current + (direction < 0 ? count - 1 : 1)) % count;
}

int ae_pvec_window(int first, int focus, int count, int shown)
{
	if (count <= shown)
		return 0;
	if (focus < first)
		first = focus;
	if (focus >= first + shown)
		first = focus - shown + 1;
	if (first > count - shown)
		first = count - shown;
	return first < 0 ? 0 : first;
}

int ae_pvec_page(int focus, int count, int direction, int shown)
{
	int next = focus + (direction < 0 ? -shown : shown);

	if (count <= 0)
		return 0;
	return next < 0 ? 0 : next > count - 1 ? count - 1 : next;
}

int ae_pvec_group_jump(int focus, int const *starts, int groups, int direction)
{
	int each, target = -1;

	for (each = 0; each < groups; each++)
	{
		if (direction > 0 && starts[each] > focus)
		{
			target = starts[each];
			break;
		}
		if (direction < 0 && starts[each] < focus)
			target = starts[each];
	}
	return target < 0 ? focus : target;
}

void ae_pvec_time_text(long seconds, char *out, int size)
{
	if (seconds < 0)
		seconds = 0;
	if (seconds >= 3600)
		snprintf(out, (size_t)size, "%ld:%02ld:%02ld", seconds / 3600, seconds / 60 % 60, seconds % 60);
	else
		snprintf(out, (size_t)size, "%ld:%02ld", seconds / 60, seconds % 60);
}

char const *ae_pvec_difficulty_name(int difficulty)
{
	static char const *const names[4] = { "EASY", "NORMAL", "HEROIC", "LEGENDARY" };

	return difficulty >= 0 && difficulty < 4 ? names[difficulty] : "";
}

void ae_pvec_reached_text(int set, int round, int wave, char *out, int size)
{
	snprintf(out, (size_t)size, "%d \xC2\xB7 %d \xC2\xB7 %d", set, round, wave);
}

int ae_pvec_record_is_firefight(int best_set, int best_wave)
{
	return best_set > 0 || best_wave > 0;
}

void ae_pvec_counter_text(long progress, long target, char *out, int size)
{
	snprintf(out, (size_t)size, "%ld OF %ld", progress, target);
}
