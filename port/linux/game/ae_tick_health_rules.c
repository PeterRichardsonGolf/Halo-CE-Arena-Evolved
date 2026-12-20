/*
AE_TICK_HEALTH_RULES.C

See ae_tick_health_rules.h.
*/

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ae_tick_health_rules.h"

double ae_tick_rate(long frames, double wall_s)
{
	return wall_s > 0.0 && frames > 0 ? (double)frames / wall_s : 0.0;
}

double ae_tick_cpu_percent(double cpu_before_s, double cpu_now_s, double wall_s)
{
	if (wall_s <= 0.0 || cpu_now_s <= cpu_before_s)
		return 0.0;
	return 100.0 * (cpu_now_s - cpu_before_s) / wall_s;
}

static const struct ae_tick_thread *find_thread(const struct ae_tick_sample *sample, long tid)
{
	int index;

	for (index = 0; sample && index < sample->thread_count; index++)
		if (sample->threads[index].tid == tid)
			return &sample->threads[index];
	return NULL;
}

/* appends to out at *length, keeping it terminated and inside size */
static void put(char *out, int size, int *length, const char *format, ...) __attribute__((format(printf, 4, 5)));

static void put(char *out, int size, int *length, const char *format, ...)
{
	va_list arguments;
	int written;

	if (*length >= size - 1)
		return;
	va_start(arguments, format);
	written = vsnprintf(out + *length, (size_t)(size - *length), format, arguments);
	va_end(arguments);
	if (written < 0)
		written = 0;
	*length += written < size - *length ? written : size - *length - 1;
}

int ae_tick_health_format(char *out, int size, const struct ae_tick_sample *prev, const struct ae_tick_sample *now)
{
	int length = 0;
	double wall;
	double shares[AE_TICK_THREADS];
	int order[AE_TICK_THREADS];
	int count, index, other, shown = 0, more = 0;

	if (!out || size <= 0)
		return 0;
	out[0] = 0;
	if (!now)
		return 0;
	wall = prev ? now->wall_s - prev->wall_s : 0.0;
	put(out, size, &length, " tick=%.1f/%ldHz slow=%ld worst=%.1fms", ae_tick_rate(now->frames, wall), now->target_hz,
		now->slow, now->longest_ms);
	count = now->thread_count < AE_TICK_THREADS ? now->thread_count : AE_TICK_THREADS;
	for (index = 0; prev && index < count; index++)
	{
		const struct ae_tick_thread *before = find_thread(prev, now->threads[index].tid);

		shares[index] = ae_tick_cpu_percent(before ? before->cpu_s : 0.0, now->threads[index].cpu_s, wall);
		order[index] = index;
	}
	/* (busiest first; the threads are few) */
	for (index = 1; prev && index < count; index++)
		for (other = index; other > 0 && shares[order[other]] > shares[order[other - 1]]; other--)
		{
			int swap = order[other];

			order[other] = order[other - 1];
			order[other - 1] = swap;
		}
	if (prev && count > 0)
	{
		put(out, size, &length, " cpu");
		for (index = 0; index < count; index++)
		{
			const struct ae_tick_thread *thread = &now->threads[order[index]];

			if (shares[order[index]] < AE_TICK_MIN_PERCENT)
				break;
			if (shown >= AE_TICK_SHOWN)
			{
				more++;
				continue;
			}
			put(out, size, &length, " %s=%.0f%%", thread->tid == now->main_tid ? "main" : thread->name,
				shares[order[index]]);
			shown++;
		}
		if (!shown)
			put(out, size, &length, " idle");
		if (more)
			put(out, size, &length, " +%d", more);
	}
	if (prev && now->cgroup_known && prev->cgroup_known && now->throttled_n >= prev->throttled_n &&
		now->throttled_us >= prev->throttled_us)
		put(out, size, &length, " throttled=%lld/%lldms", now->throttled_n - prev->throttled_n,
			(now->throttled_us - prev->throttled_us) / 1000);
	return length;
}
