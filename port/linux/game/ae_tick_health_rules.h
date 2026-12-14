/*
AE_TICK_HEALTH_RULES.H

The tail of a dedicated server's once-a-minute health line (port/linux/src/ae_tick_health.c reads the numbers, this
turns two samples a minute apart into text). Pure rules (port/linux/tests/ae_tick_health_rules_test.c).

- Kept: the frames the server ran in the minute against the frames its target rate asks for (server.frame_rate, 10 while
  idle), as a rate: "tick=59.9/60".
- Slow: the frames whose work took longer than the target period, and the longest frame's work.
- CPU: each thread's share of one core over the minute (its CPU seconds since the last sample, over the wall seconds),
  the main thread as "main", the others by their names; the busiest AE_TICK_SHOWN of those at or over 1 %.
- Throttling: the cgroup's throttled periods and throttled microseconds in the minute, when its cpu.stat was read.
*/

#ifndef AE_TICK_HEALTH_RULES_H
#define AE_TICK_HEALTH_RULES_H

#define AE_TICK_THREADS 64
#define AE_TICK_SHOWN 6
#define AE_TICK_MIN_PERCENT 1.0

struct ae_tick_thread
{
	long tid;
	char name[16];
	/* user + system CPU seconds the thread has used since it started */
	double cpu_s;
};

struct ae_tick_sample
{
	/* seconds since the process started (any steady clock; only the difference between two samples is used) */
	double wall_s;
	/* since the last sample: the frames run, those slower than their period, the longest frame's work (ms) */
	long frames, slow;
	double longest_ms;
	/* the rate asked for (frames a second) */
	long target_hz;
	long main_tid;
	int thread_count;
	struct ae_tick_thread threads[AE_TICK_THREADS];
	/* cpu.stat's nr_throttled and throttled_usec, when it was read */
	int cgroup_known;
	long long throttled_n, throttled_us;
};

/* the frames' rate kept as a rate: frames / wall_s, 0 for no time */
double ae_tick_rate(long frames, double wall_s);

/* a thread's share of one core, in percent, between two samples of its CPU seconds (0 for no time or a step back) */
double ae_tick_cpu_percent(double cpu_before_s, double cpu_now_s, double wall_s);

/* the text for the health line's end, starting with a space: tick, slow, longest, the threads' CPU, the throttling
(the throttling of the minute when prev has it too). prev may be NULL: no thread shares and no throttling. Returns
the length (0 and an empty text when size is too small to hold anything) */
int ae_tick_health_format(char *out, int size, const struct ae_tick_sample *prev, const struct ae_tick_sample *now);

#endif
