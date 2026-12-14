/*
AE_TICK_HEALTH.C

The numbers of ae_tick_health.h: the frames counted as the server paces them, the threads' CPU from /proc, the cgroup's
cpu.stat. The text is port/linux/game/ae_tick_health_rules.c's.
*/

#include "ae_tick_health.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "../game/ae_tick_health_rules.h"

int config_boolean(const char *name);
int halo_server_headless(void);

static struct
{
	long frames, slow;
	double longest_ms;
	long target_hz;
	struct ae_tick_sample last;
	int have_last;
} health;

#ifdef __linux__

#include <dirent.h>
#include <unistd.h>

/* every thread of this process: its id, name and CPU seconds, from /proc/self/task/<tid>/stat (the name is in
brackets and can hold spaces and brackets: the last bracket ends it) */
static void read_threads(struct ae_tick_sample *sample)
{
	DIR *directory = opendir("/proc/self/task");
	struct dirent *entry;
	double tick = (double)sysconf(_SC_CLK_TCK);

	if (!directory)
		return;
	while ((entry = readdir(directory)) != NULL && sample->thread_count < AE_TICK_THREADS)
	{
		char path[64], text[512], *open, *close;
		FILE *file;
		unsigned long user, system;
		struct ae_tick_thread *thread = &sample->threads[sample->thread_count];
		size_t length;

		if (entry->d_name[0] < '0' || entry->d_name[0] > '9')
			continue;
		snprintf(path, sizeof(path), "/proc/self/task/%s/stat", entry->d_name);
		file = fopen(path, "r");
		if (!file)
			continue;
		length = fread(text, 1, sizeof(text) - 1, file);
		fclose(file);
		text[length] = 0;
		open = strchr(text, '(');
		close = strrchr(text, ')');
		if (!open || !close || close < open)
			continue;
		/* (after the name: state, then the 3rd to 11th fields, then utime and stime, the 14th and 15th overall) */
		if (sscanf(close + 1, " %*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu", &user, &system) != 2)
			continue;
		thread->tid = atol(entry->d_name);
		*close = 0;
		snprintf(thread->name, sizeof(thread->name), "%s", open + 1);
		thread->cpu_s = tick > 0.0 ? (double)(user + system) / tick : 0.0;
		sample->thread_count++;
	}
	closedir(directory);
}

/* this process's cgroup (v2) cpu.stat: nr_throttled and throttled_usec; not read (left unknown) when it is not there */
static void read_cgroup(struct ae_tick_sample *sample)
{
	char line[512], path[600];
	FILE *file = fopen("/proc/self/cgroup", "r");
	const char *group = "";
	char found[400] = "";
	int have_n = 0, have_us = 0;

	if (file)
	{
		while (fgets(line, sizeof(line), file))
			if (!strncmp(line, "0::", 3))
			{
				size_t length = strcspn(line + 3, "\n");

				if (length < sizeof(found))
				{
					memcpy(found, line + 3, length);
					found[length] = 0;
					group = found;
				}
			}
		fclose(file);
	}
	snprintf(path, sizeof(path), "/sys/fs/cgroup%s/cpu.stat", group);
	file = fopen(path, "r");
	if (!file && group[0])
		file = fopen("/sys/fs/cgroup/cpu.stat", "r");
	if (!file)
		return;
	while (fgets(line, sizeof(line), file))
	{
		long long value;

		if (sscanf(line, "nr_throttled %lld", &value) == 1)
		{
			sample->throttled_n = value;
			have_n = 1;
		}
		else if (sscanf(line, "throttled_usec %lld", &value) == 1)
		{
			sample->throttled_us = value;
			have_us = 1;
		}
	}
	fclose(file);
	sample->cgroup_known = have_n && have_us;
}

#else

static void read_threads(struct ae_tick_sample *sample)
{
	(void)sample;
}

static void read_cgroup(struct ae_tick_sample *sample)
{
	(void)sample;
}

#endif

static double wall_seconds(void)
{
	return (double)SDL_GetTicksNS() / 1.0e9;
}

/* the numbers now: the frames counted since the last sample, the threads, the cgroup */
static void take(struct ae_tick_sample *now)
{
	memset(now, 0, sizeof(*now));
	now->wall_s = wall_seconds();
	now->frames = health.frames;
	now->slow = health.slow;
	now->longest_ms = health.longest_ms;
	now->target_hz = health.target_hz;
#ifdef __linux__
	now->main_tid = (long)getpid();
#endif
	read_threads(now);
	read_cgroup(now);
}

void ae_tick_health_frame(double work_ms, long target_hz)
{
	health.target_hz = target_hz;
	/* (the first frame starts the first minute's baseline: its threads' CPU and the cgroup's throttling then) */
	if (!health.have_last)
	{
		take(&health.last);
		health.have_last = 1;
		health.frames = health.slow = 0;
		health.longest_ms = 0.0;
	}
	if (work_ms < 0.0)
		return;
	health.frames++;
	if (target_hz > 0 && work_ms > 1000.0 / (double)target_hz)
		health.slow++;
	if (work_ms > health.longest_ms)
		health.longest_ms = work_ms;
}

void ae_tick_health_text(char *out, int size)
{
	struct ae_tick_sample now;

	if (out && size > 0)
		out[0] = 0;
	if (!out || size <= 0 || !halo_server_headless() || !config_boolean("server.tick_health") || !health.have_last)
		return;
	take(&now);
	ae_tick_health_format(out, size, &health.last, &now);
	health.last = now;
	health.frames = health.slow = 0;
	health.longest_ms = 0.0;
}
