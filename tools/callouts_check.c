/*
CALLOUTS_CHECK.C

A check of the callouts' plan (source/game/callouts.c), built with the
game's flags by tools/test_linux_port.py and run with the voice pack's
folder (port/assets/voices/cori): a game of Blood Gulch's power items
(overshield every minute, rockets every 90 s, sniper and camo every 2
minutes, an OS/CAMO spot every 3) played through stand-ins for game time,
the item timers and the mixer, at each CALLOUT DETAIL, with the clips'
real lengths. Checks that an item alone is called on its 10 s mark and is
up on its spawn's tick; that a wave's calls end by its 10 s mark (VERBOSE's
by its count's "five", 5 s later) and start at most 6 s (VERBOSE 8 s) before
it; VERBOSE's "five" .. "one" before every power item, the others' before the
rockets only; that the clock's "ten" gives way to an
item call due then and its "nine" .. "one" go on; that "is up" comes
before the minute; MINIMAL's one line and no beeps; VERBOSE's lists; and an
OS/CAMO spot's item said up as soon as seen, else "powerup is up" half a
second later. ITEMS + COUNTDOWN in a game with a 6-minute time limit: "five
minutes", "one minute" and "thirty seconds left" off the time left (none of
the count up's), "nine" .. "one" on the last seconds, nothing after the end;
a time left set mid-game moves them; MINIMAL's words only; none without a
time limit or in Infection. Prints each wave's calls (spawn, start, end) and
PASS, or the failures.
*/

#define BUILDING_CSERIES
#include "cseries/cseries.h"

#include "game/callouts.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/item_timers.h"
#include "hs/hs.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the C library's own, not the game's stand-ins for Xbox paths and MSVC's
formats, port/linux/include/stdio.h) */
#undef fopen
#undef snprintf
#undef vsnprintf
#undef sprintf
#undef vsprintf
#undef printf
#undef vprintf

#define CHECK_TICKS 11100
#define MAXIMUM_PLAYED 2000
#define MAXIMUM_CLIPS 128

/* ---------- stand-ins for the game */

static long check_now;
static char const *check_callouts = "items_clock";
static char const *check_detail = "standard";
static unsigned long check_changes = 1;
static int check_mixed_seen = 1;	/* the OS/CAMO spot's item is seen at its spawn */
static int check_mixed_class = _item_timer_camo;
static int failures;

static struct item_timer timers[8];
static short timer_count;

/* (the game's own C library, which its headers may name in place of the
C library's) */
#undef memcmp
#undef memset
#undef memcpy
#undef strcmp
#undef strncmp
#undef strncpy
#undef strlen
#undef strcpy
long csmemcmp(const void *p1, const void *p2, unsigned long size) { return memcmp(p1, p2, size); }
void *csmemcpy(void *destination, const void *source, unsigned long size) { return memcpy(destination, source, size); }
long csstrncmp(const char *s1, const char *s2, unsigned long size) { return strncmp(s1, s2, size); }
char *csstrcpy(char *destination, const char *source) { return strcpy(destination, source); }
void *csmemset(void *buffer, long c, unsigned long size) { return memset(buffer, (int)c, size); }
long csstrcmp(const char *s1, const char *s2) { return strcmp(s1, s2); }
char *csstrncpy(char *s1, const char *s2, unsigned long size) { return strncpy(s1, s2, size); }
unsigned long csstrlen(const char *s1) { return strlen(s1); }
char *csprintf(char *buffer, char *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	vsprintf(buffer, format, arguments);
	va_end(arguments);
	return buffer;
}

long game_time_get(void) { return check_now; }
boolean game_time_get_paused(void) { return FALSE; }
boolean game_engine_running(void) { return TRUE; }
boolean game_engine_game_over(void) { return FALSE; }
boolean hs_scenario_is_nhe(void) { return FALSE; }
boolean game_engine_pregame_countdown_covers(long time) { return time < 0; }
/* (the gametype's TIMERS level: HUD, else LINE OF SIGHT's check) */
static short check_timers_level = _timers_hud;
short game_engine_timers_level(void) { return check_timers_level; }
static boolean check_training = FALSE;
boolean game_engine_training(void) { return check_training; }
int config_boolean(char const *name) { (void)name; return 0; }
/* (the gametype's time limit, a time left set by hand, Infection) */
static struct game_variant_options check_options;
struct game_variant_options const *game_variant_options_get(void) { return &check_options; }
static long check_time_extra;
long ae_dev_cmd_time_extra(void) { return check_time_extra; }
static boolean check_infection = FALSE;
boolean infection_enabled(void) { return check_infection; }
static boolean check_firefight = FALSE;
boolean firefight_active(void) { return check_firefight; }

char const *config_string(char const *name)
{
	if (!strcmp(name, "game.callouts"))
		return check_callouts;
	if (!strcmp(name, "game.callout_voice"))
		return "cori";
	if (!strcmp(name, "game.callout_detail"))
		return check_detail;
	return NULL;
}

unsigned long config_changes(void) { return check_changes; }

short item_timers_count(void) { return timer_count; }
struct item_timer const *item_timers_get(short index)
{
	return index >= 0 && index < timer_count ? &timers[index] : NULL;
}

short item_timer_spawned_class(struct item_timer const *timer)
{
	long since = check_now % timer->period_ticks;

	if (check_now < timer->period_ticks || since >= 20 * TICKS_PER_SECOND)
		return NONE;
	if ((timer->classes & (timer->classes - 1)) == 0)
		return timer->timer_class;
	return check_mixed_seen ? check_mixed_class : NONE;
}

/* ---------- the voice: the pack's WAVs' lengths, and a clip "playing"
for its length in game time */

static int clip_count;
static long clip_milliseconds[MAXIMUM_CLIPS];
static long playing_until_ms = -1;

static long wav_milliseconds(char const *folder, char const *name)
{
	char path[1024];
	unsigned char header[4096];
	FILE *file;
	size_t length;
	size_t offset;
	unsigned long rate = 0, block = 0, data = 0;

	snprintf(path, sizeof(path), "%s/%s.wav", folder, name);
	file = fopen(path, "rb");
	if (!file)
		return 0;
	length = fread(header, 1, sizeof(header), file);
	fclose(file);
	for (offset = 12; offset + 8 <= length;)
	{
		unsigned long size = header[offset + 4] | header[offset + 5] << 8 | header[offset + 6] << 16 |
			(unsigned long)header[offset + 7] << 24;

		if (!memcmp(header + offset, "fmt ", 4))
		{
			rate = header[offset + 12] | header[offset + 13] << 8 | header[offset + 14] << 16;
			block = header[offset + 20] | header[offset + 21] << 8;
		}
		else if (!memcmp(header + offset, "data", 4))
		{
			data = size;
			break;
		}
		offset += 8 + size + (size & 1);
	}
	if (!rate || !block)
		return 0;
	return (long)((double)(data / block) * 1000.0 / rate + 0.999);
}

static char const *voice_folder;
/* the clips the pack is played without, NULL for none */
static char const *const *check_missing;

int platform_callout_voice_load(char const *pack, char const *const *names, int count)
{
	int index;

	(void)pack;
	clip_count = count < MAXIMUM_CLIPS ? count : MAXIMUM_CLIPS;
	for (index = 0; index < clip_count; index++)
	{
		int missing;

		clip_milliseconds[index] = wav_milliseconds(voice_folder, names[index]);
		for (missing = 0; check_missing && check_missing[missing]; missing++)
		{
			if (!strcmp(names[index], check_missing[missing]))
				clip_milliseconds[index] = 0;
		}
	}
	return clip_count;
}

void platform_callout_voice_unload(void) { }
long platform_callout_voice_milliseconds(int clip)
{
	return clip >= 0 && clip < clip_count ? clip_milliseconds[clip] : 0;
}
int platform_callout_voice_play(int clip)
{
	if (clip < 0 || clip >= clip_count || clip_milliseconds[clip] <= 0)
		return 0;
	playing_until_ms = check_now * 1000 / TICKS_PER_SECOND + clip_milliseconds[clip];
	return 1;
}
/* (the mixer's queue: a word follows the one playing gap ms after it ends,
or gap ms from now if none plays, while none waits to start) */
static long queued_start_ms = -1;
int platform_callout_voice_queue(int clip, long gap_milliseconds)
{
	long now_ms = check_now * 1000 / TICKS_PER_SECOND;

	if (clip < 0 || clip >= clip_count || clip_milliseconds[clip] <= 0 || queued_start_ms > now_ms)
		return 0;
	queued_start_ms = (playing_until_ms > now_ms ? playing_until_ms : now_ms) + gap_milliseconds;
	playing_until_ms = queued_start_ms + clip_milliseconds[clip];
	return 1;
}
void platform_callout_voice_stop(void) { playing_until_ms = -1; queued_start_ms = -1; }
int platform_callout_voice_busy(void) { return check_now * 1000 / TICKS_PER_SECOND < playing_until_ms; }

/* ---------- the log: each call said, as debug.txt has it */

struct played
{
	long tick;
	long ticks;
	long due;
	long spawn;	/* NONE: the clock's */
	char clip[64];
};

static struct played played[MAXIMUM_PLAYED];
static int played_count;
static int left_out_ten;

void platform_log(char const *format, ...)
{
	char line[512];
	struct played call;
	char const *spawns;
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	if (getenv("CALLOUTS_CHECK_LOG"))
		printf("  log: %s\n", line);
	if (!strncmp(line, "callouts: ten due at tick", 25) && strstr(line, "left out"))
		left_out_ten++;
	memset(&call, 0, sizeof(call));
	if (sscanf(line, "callouts: tick %ld joined %63s [%ld ticks] (due at tick %ld", &call.tick, call.clip,
		&call.ticks, &call.due) == 4)
	{
		/* (a word queued to follow the one playing: at the tick it starts) */
		call.tick = queued_start_ms * TICKS_PER_SECOND / 1000;
	}
	else if (sscanf(line, "callouts: tick %ld %63s [%ld ticks] (due at tick %ld", &call.tick, call.clip, &call.ticks,
		&call.due) != 4 || !strcmp(call.clip, "dropped"))
	{
		return;
	}
	spawns = strstr(line, "spawns at tick ");
	call.spawn = spawns ? atol(spawns + 15) : NONE;
	if (played_count < MAXIMUM_PLAYED)
		played[played_count++] = call;
}

/* ---------- the check */

static void fail(char const *format, ...)
{
	va_list arguments;

	printf("FAIL [%s]: ", check_detail);
	va_start(arguments, format);
	vprintf(format, arguments);
	va_end(arguments);
	printf("\n");
	failures++;
}

static void timer_add(char const *label, long seconds, short timer_class, unsigned short classes)
{
	struct item_timer *timer = &timers[timer_count++];
	int index;

	memset(timer, 0, sizeof(*timer));
	timer->period_ticks = seconds * TICKS_PER_SECOND;
	timer->timer_class = timer_class;
	timer->classes = classes;
	timer->side = _item_timer_side_middle;
	for (index = 0; label[index] && index < 15; index++)
		timer->label[index] = (wchar_t)label[index];
}

static struct played const *played_at(long tick, char const *clip)
{
	int index;

	for (index = 0; index < played_count; index++)
	{
		if (played[index].tick == tick && (!clip || !strcmp(played[index].clip, clip)))
			return &played[index];
	}
	return NULL;
}

static struct played const *played_due(long due, char const *clip)
{
	int index;

	for (index = 0; index < played_count; index++)
	{
		if (played[index].due == due && !strcmp(played[index].clip, clip))
			return &played[index];
	}
	return NULL;
}

static int is_beep(char const *clip)
{
	return !strncmp(clip, "beep", 4);
}

static void play(char const *detail, int mixed_seen)
{
	check_detail = detail;
	check_mixed_seen = mixed_seen;
	check_changes++;
	played_count = 0;
	left_out_ten = 0;
	callouts_map_begin();
	for (check_now = 1; check_now <= CHECK_TICKS; check_now++)
		callouts_update();
}

/* each wave's calls before its spawn (spawn - 10 s their moment) and at it */
static void waves_print_and_check(long most_earlier, long most_later)
{
	long spawn;

	printf("%-9s %-6s %-36s %6s %6s %6s\n", "detail", "spawn", "call", "due", "start", "end");
	for (spawn = 1800; spawn <= CHECK_TICKS - 300; spawn += 900)
	{
		long mark = spawn - 10 * TICKS_PER_SECOND;
		long first = -1, last = -1;
		int names = 0, beeps = 0;
		int index;

		for (index = 0; index < played_count; index++)
		{
			struct played const *call = &played[index];

			if (call->spawn != spawn)
				continue;
			printf("%-9s %-6ld %-36s %6ld %6ld %6ld\n", check_detail, spawn, call->clip, call->due, call->tick,
				call->tick + call->ticks);
			if (call->due != mark)
				continue;
			if (first < 0)
				first = call->tick;
			last = call->tick + call->ticks;
			if (is_beep(call->clip))
				beeps++;
			else
				names++;
		}
		if (first < 0)
			continue;
		if (names == 1)
		{
			/* (one line: on its mark when the wave is one item, else ending
			by it) */
			struct played const *line = NULL;

			for (index = 0; index < played_count; index++)
			{
				if (played[index].spawn == spawn && played[index].due == mark && !is_beep(played[index].clip))
					line = &played[index];
			}
			if (line->tick != mark && line->tick + line->ticks > mark + 1)
				fail("spawn %ld: its call %s at tick %ld, not on its mark %ld nor ending by it", spawn, line->clip,
					line->tick, mark);
		}
		else if (last > mark + most_later + 1)
		{
			fail("spawn %ld: its wave's calls end at tick %ld, after its mark %ld (+%ld)", spawn, last, mark,
				most_later);
		}
		if (first < mark - most_earlier - TICKS_PER_SECOND)
			fail("spawn %ld: its calls start at tick %ld, more than allowed before its mark %ld", spawn, first, mark);
		if (!strcmp(check_detail, "minimal") && (beeps || names != 1))
			fail("spawn %ld: %d beeps and %d lines before it, not one line", spawn, beeps, names);
	}
}

static void check_detail_level(char const *detail, long most_earlier, long most_later)
{
	int index;
	struct played const *call;

	play(detail, 1);
	waves_print_and_check(most_earlier, most_later);

	/* (an overshield alone at 1:00: on its mark and its spawn; the clock's
	"ten" said by it; "nine" .. "one" go on; "is up", then the minute) */
	call = played_at(1500, NULL);
	if (!call || strcmp(call->clip, "overshield_in_ten"))
		fail("overshield_in_ten not on its mark (tick 1500): %s", call ? call->clip : "nothing");
	if (played_due(1500, "ten"))
		fail("the clock's ten said with an item's call due then");
	if (strcmp(detail, "minimal") && !left_out_ten)
		fail("no clock ten left out for an item call");
	for (index = 3; strcmp(detail, "minimal") && index <= 9; index++)
	{
		static char const *const numbers[] = { "", "nine", "eight", "seven", "six", "five", "four", "three", "two",
			"one" };

		if (!played_at(1500 + index * TICKS_PER_SECOND, numbers[index]))
			fail("the clock's %s not at tick %ld", numbers[index], 1500 + index * TICKS_PER_SECOND);
	}
	call = played_at(1800, NULL);
	if (!call || strcmp(call->clip, "overshield_up"))
		fail("overshield_up not on its spawn's tick 1800: %s", call ? call->clip : "nothing");
	call = played_due(1815, "one_minute");
	if (!call || call->tick < 1800 + 30)
		fail("one_minute not said after overshield_up");
	else if (call->tick > 1800 + 30 + 2 * TICKS_PER_SECOND)
		fail("one_minute at tick %ld: long after overshield_up", call->tick);
	/* (the rockets alone at 1:30: the same; "five" .. "one" before them but
	for MINIMAL) */
	if (!played_at(2400, "rockets_in_ten"))
		fail("rockets_in_ten not on its mark (tick 2400)");
	if (!played_at(2700, "rockets_up"))
		fail("rockets_up not on its spawn's tick 2700");
	if (!strcmp(detail, "minimal") == !!played_due(2550, "five"))
		fail("the rockets' five %s", strcmp(detail, "minimal") ? "missing" : "said in MINIMAL");

	for (index = 0; index < played_count; index++)
	{
		if (!strcmp(detail, "minimal") && (is_beep(played[index].clip) || !strcmp(played[index].clip, "twenty_seconds") ||
			!strcmp(played[index].clip, "nine")))
		{
			fail("MINIMAL said %s at tick %ld", played[index].clip, played[index].tick);
			break;
		}
		if (strcmp(detail, "verbose") && (!strcmp(played[index].clip, "and") || !strcmp(played[index].clip, "in_ten")))
		{
			fail("%s said at tick %ld outside VERBOSE", played[index].clip, played[index].tick);
			break;
		}
	}

	/* (the wave at 3:00, every item: its spawn's calls from the tick) */
	call = played_at(5400, NULL);
	if (!call || call->spawn != 5400 || !strstr(call->clip, "_up"))
		fail("no is up on the 3:00 wave's tick 5400: %s", call ? call->clip : "nothing");
	if (!strcmp(detail, "minimal"))
	{
		int ups = 0;

		for (index = 0; index < played_count; index++)
			ups += played[index].spawn == 5400 && played[index].due == 5400;
		if (ups != 1)
			fail("MINIMAL's 3:00 wave said %d is up calls, not one", ups);
	}
	if (!strcmp(detail, "verbose"))
	{
		if (!played_due(5400 - 300, "and"))
			fail("VERBOSE's 3:00 wave has no list");
		if (played_due(5400, "overshield_camo_up"))
			fail("VERBOSE said overshield_camo_up");
	}
	if (!strcmp(detail, "standard") && !played_due(5400 - 300, "weapons_and_power_items_in_ten"))
		fail("STANDARD's 3:00 wave not weapons_and_power_items_in_ten");
	if (!strcmp(detail, "standard") && !played_due(5400, "weapons_and_power_items_up"))
		fail("STANDARD's 3:00 wave not weapons_and_power_items_up");
}

/* ITEMS + COUNTDOWN with a time limit of minutes, and from tick extra_at (0: none) a time left of extra_left ticks */
static void play_countdown(char const *detail, short minutes, long extra_at, long extra_left)
{
	check_callouts = "items_countdown";
	check_detail = detail;
	check_mixed_seen = 1;
	check_options.time_limit = minutes;
	check_time_extra = 0;
	check_changes++;
	played_count = 0;
	left_out_ten = 0;
	callouts_map_begin();
	for (check_now = 1; check_now <= CHECK_TICKS; check_now++)
	{
		if (extra_at && check_now == extra_at)
			check_time_extra = extra_left - (minutes * 60L * TICKS_PER_SECOND - check_now);
		callouts_update();
	}
	check_callouts = "items_clock";
	check_options.time_limit = 0;
	check_time_extra = 0;
}

/* the clock's calls (no spawn) said, of a clip (NULL: any) */
static int clock_calls(char const *clip)
{
	int index;
	int count = 0;

	for (index = 0; index < played_count; index++)
		count += played[index].spawn == NONE && (!clip || !strcmp(played[index].clip, clip));
	return count;
}

static void check_countdown(void)
{
	static char const *const numbers[] = { "", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine",
		"ten" };
	static char const *const count_up[] = { "two_minutes", "three_minutes", "four_minutes", "six_minutes",
		"twenty_seconds", NULL };
	struct played const *call;
	int index;

	/* (6 minutes: the end at tick 10800; 5:00 left at tick 1800, on the overshield's spawn: its beep left out, "five
	minutes" after overshield_up) */
	play_countdown("standard", 6, 0, 0);
	call = played_due(1815, "five_minutes");
	if (!call)
		fail("countdown: no five_minutes due at tick 1815");
	else if (call->tick < 1800 + 30 || call->tick > 1800 + 30 + 2 * TICKS_PER_SECOND)
		fail("countdown: five_minutes at tick %ld, not just after overshield_up", call->tick);
	if (played_due(1815, "one_minute"))
		fail("countdown: the count up's one_minute said");
	if (!played_due(9015, "one_minute"))
		fail("countdown: no one_minute due at tick 9015");
	if (!played_due(9915, "thirty_seconds_left"))
		fail("countdown: no thirty_seconds_left due at tick 9915");
	if (!played_at(9900, NULL) || !is_beep(played_at(9900, NULL)->clip))
		fail("countdown: no beep at tick 9900, 30 s left");
	/* ("ten" at tick 10500 gives way to the 6:00 wave's call due then) */
	for (index = 9; index >= 1; index--)
	{
		if (!played_at(10800 - index * TICKS_PER_SECOND, numbers[index]))
			fail("countdown: %s not at tick %ld", numbers[index], 10800 - index * TICKS_PER_SECOND);
	}
	for (index = 0; count_up[index]; index++)
	{
		if (clock_calls(count_up[index]))
			fail("countdown: the count up's %s said", count_up[index]);
	}
	for (index = 0; index < played_count; index++)
	{
		if (played[index].spawn == NONE && played[index].due >= 10800)
		{
			fail("countdown: %s due at tick %ld, after the end", played[index].clip, played[index].due);
			break;
		}
	}
	printf("COUNTDOWN 6 minutes: %d clock calls\n", clock_calls(NULL));

	/* (2500 ticks left set at tick 2000: the end at tick 4500; "one minute" due at tick 2715 after rockets_up,
	thirty at 3615 after the 2:00 wave's is up, "ten" .. "one" at 4200 .. 4470; the 6-minute end's calls not said) */
	play_countdown("standard", 6, 2000, 2500);
	if (!played_due(1815, "five_minutes"))
		fail("countdown, time set: no five_minutes before it");
	if (!played_due(2715, "one_minute"))
		fail("countdown, time set: no one_minute due at tick 2715");
	if (!played_due(3615, "thirty_seconds_left"))
		fail("countdown, time set: no thirty_seconds_left due at tick 3615");
	for (index = 10; index >= 1; index--)
	{
		if (!played_at(4500 - index * TICKS_PER_SECOND, numbers[index]))
			fail("countdown, time set: %s not at tick %ld", numbers[index], 4500 - index * TICKS_PER_SECOND);
	}
	if (played_due(9015, "one_minute") || played_due(9915, "thirty_seconds_left"))
		fail("countdown, time set: the old end's calls said");
	for (index = 0; index < played_count; index++)
	{
		if (played[index].spawn == NONE && played[index].due >= 4500)
		{
			fail("countdown, time set: %s due at tick %ld, after the end", played[index].clip, played[index].due);
			break;
		}
	}

	/* (MINIMAL: the words, no beeps nor numbers) */
	play_countdown("minimal", 6, 0, 0);
	if (!played_due(1815, "five_minutes") || !played_due(9015, "one_minute") ||
		!played_due(9915, "thirty_seconds_left"))
	{
		fail("countdown MINIMAL: its words missing");
	}
	for (index = 0; index < played_count; index++)
	{
		if (played[index].spawn == NONE && (is_beep(played[index].clip) || !strcmp(played[index].clip, "nine") ||
			!strcmp(played[index].clip, "one")))
		{
			fail("countdown MINIMAL: %s at tick %ld", played[index].clip, played[index].tick);
			break;
		}
	}

	/* (no time limit, or Infection: no clock calls, the items' calls stay) */
	play_countdown("standard", 0, 0, 0);
	if (clock_calls(NULL))
		fail("countdown without a time limit: %d clock calls", clock_calls(NULL));
	if (!played_at(1500, "overshield_in_ten"))
		fail("countdown without a time limit: no item calls");
	check_infection = TRUE;
	play_countdown("standard", 6, 0, 0);
	check_infection = FALSE;
	if (clock_calls(NULL))
		fail("countdown in Infection: %d clock calls", clock_calls(NULL));
	/* (Firefight: its announcer talks; none of the callouts, clock or items) */
	check_firefight = TRUE;
	play_countdown("standard", 6, 0, 0);
	/* (and item_timers.c skips the spawn walk only its item calls need) */
	if (callouts_items_called())
		fail("Firefight: callouts_items_called() is TRUE");
	check_firefight = FALSE;
	if (played_count)
		fail("countdown in Firefight: %d calls, first %s at tick %ld", played_count, played[0].clip, played[0].tick);
}

int main(int argc, char **argv)
{
	struct played const *call;

	if (argc < 2)
	{
		printf("usage: callouts_check <voice pack folder>\n");
		return 2;
	}
	voice_folder = argv[1];
	if (wav_milliseconds(voice_folder, "overshield_in_ten") <= 0)
	{
		printf("FAIL: no voice pack in %s\n", voice_folder);
		return 1;
	}
	timer_add("ROCKETS", 90, _item_timer_rockets, 1 << _item_timer_rockets);
	timer_add("SNIPER", 120, _item_timer_sniper, 1 << _item_timer_sniper);
	timer_add("OS", 60, _item_timer_overshield, 1 << _item_timer_overshield);
	timer_add("CAMO", 120, _item_timer_camo, 1 << _item_timer_camo);
	timer_add("OS/CAMO", 180, _item_timer_overshield, (1 << _item_timer_overshield) | (1 << _item_timer_camo));
	/* (rockets spawning every 5 s: never called, nor counted) */
	timer_add("FAST ROCKETS", 5, _item_timer_rockets, 1 << _item_timer_rockets);

	check_detail_level("minimal", 6 * TICKS_PER_SECOND, 0);
	check_detail_level("standard", 6 * TICKS_PER_SECOND, 0);
	check_detail_level("verbose", 8 * TICKS_PER_SECOND, 5 * TICKS_PER_SECOND);
	check_countdown();

	/* (the OS/CAMO spot's item seen at once: said up at once, by its item) */
	check_mixed_class = _item_timer_camo;
	play("verbose", 1);
	call = played_at(5400, NULL);
	if (!call || !strstr(call->clip, "_up"))
		fail("the 3:00 wave's first is up not on tick 5400");
	if (played_due(5400, "powerup_up"))
		fail("powerup_up said for a spot whose item was seen");
	/* (not seen: "powerup is up" half a second after the spawn's others) */
	play("verbose", 0);
	call = played_due(5400, "powerup_up");
	if (!call)
		fail("no powerup_up for a spot whose item was not seen");
	else if (call->tick < 5400 + TICKS_PER_SECOND / 2)
		fail("powerup_up at tick %ld: before its half second wait", call->tick);
	/* (the known items' "is up" not held up by it) */
	call = played_at(5400, NULL);
	if (!call || strcmp(call->clip, "rockets_up"))
		fail("unseen spot: rockets_up not on tick 5400: %s", call ? call->clip : "nothing");
	if (!played_due(5400, "overshield_up"))
		fail("unseen spot: no overshield_up");
	play("minimal", 0);
	if (!played_at(5400, "rockets_up") || played_due(5400, "powerup_up"))
		fail("unseen spot, MINIMAL: not rockets_up alone on tick 5400");

	/* (no count for the rockets spawning every 5 s) */
	{
		int index;

		play("standard", 1);
		for (index = 0; index < played_count; index++)
		{
			if (played[index].spawn != NONE && played[index].spawn % (90 * TICKS_PER_SECOND) &&
				(!strcmp(played[index].clip, "five") || !strcmp(played[index].clip, "one")))
			{
				fail("a count at tick %ld for rockets spawning at tick %ld", played[index].tick, played[index].spawn);
				break;
			}
		}
	}

	/* (MINIMAL with a pack without the kinds' lines: said as STANDARD's
	calls, still without beeps and with the first item's "is up" only) */
	{
		static char const *const no_lines[] = { "weapons_and_power_items_in_ten", "weapons_and_powerups_in_ten",
			"power_weapons_in_ten", "power_items_in_ten", "powerups_in_ten", NULL };
		int index;
		int ups = 0;

		check_missing = no_lines;
		play("minimal", 1);
		check_missing = NULL;
		for (index = 0; index < played_count; index++)
		{
			if (is_beep(played[index].clip))
			{
				fail("MINIMAL without its lines said %s at tick %ld", played[index].clip, played[index].tick);
				break;
			}
			ups += played[index].spawn == 3600 && played[index].due == 3600;
		}
		if (!played_due(3300, "sniper_in_ten") && !played_due(3300, "camo_in_ten"))
			fail("MINIMAL without its lines: the 2:00 wave not said as STANDARD's calls");
		if (ups != 1)
			fail("MINIMAL without its lines: %d is up calls at 2:00, not one", ups);
	}

	/* (LINE OF SIGHT: no item calls, nor the rockets' count; the clock's
	calls stay) */
	{
		int index;
		int clock_calls = 0;

		check_timers_level = _timers_line_of_sight;
		play("verbose", 1);
		check_timers_level = _timers_hud;
		for (index = 0; index < played_count; index++)
		{
			if (played[index].spawn != NONE)
			{
				fail("LINE OF SIGHT: %s at tick %ld for the spawn at tick %ld", played[index].clip, played[index].tick,
					played[index].spawn);
				break;
			}
			clock_calls++;
		}
		if (!clock_calls)
			fail("LINE OF SIGHT: no clock calls");
		else
			printf("LINE OF SIGHT: %d clock calls, no item calls\n", clock_calls);
	}
	/* (LINE OF SIGHT with TRAINING: the item calls stay) */
	{
		int index;
		int item_calls = 0;

		check_timers_level = _timers_line_of_sight;
		check_training = TRUE;
		play("verbose", 1);
		check_timers_level = _timers_hud;
		check_training = FALSE;
		for (index = 0; index < played_count; index++)
			item_calls += played[index].spawn != NONE;
		if (!item_calls)
			fail("LINE OF SIGHT with TRAINING: no item calls");
		else
			printf("LINE OF SIGHT with TRAINING: %d item calls\n", item_calls);
	}

	/* (VERBOSE: "five" .. "one" before every power item, here a sniper alone every 75 s, off the clock's minutes;
	STANDARD: the rockets' only) */
	{
		static char const *const words[] = { "five", "four", "three", "two", "one" };
		int level, word;

		timer_count = 0;
		timer_add("SNIPER", 75, _item_timer_sniper, 1 << _item_timer_sniper);
		for (level = 0; level < 2; level++)
		{
			play(level ? "verbose" : "standard", 1);
			for (word = 0; word < 5; word++)
			{
				/* (the 1:15 spawn, tick 2250: "five" due at tick 2100) */
				long due = 2250 - (5 - word) * TICKS_PER_SECOND;

				if (!level != !played_due(due, words[word]))
					fail("the sniper's %s %s", words[word], level ? "missing in VERBOSE" : "said in STANDARD");
			}
		}
		printf("VERBOSE count before a sniper: checked\n");
	}

	if (failures)
	{
		printf("%d failures\n", failures);
		return 1;
	}
	printf("PASS\n");
	return 0;
}
