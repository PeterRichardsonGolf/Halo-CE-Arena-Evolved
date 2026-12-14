#include <stdio.h>
#include <string.h>

#include "ae_tick_health_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static void thread(struct ae_tick_sample *sample, long tid, const char *name, double cpu_s)
{
	struct ae_tick_thread *entry = &sample->threads[sample->thread_count++];

	entry->tid = tid;
	snprintf(entry->name, sizeof(entry->name), "%s", name);
	entry->cpu_s = cpu_s;
}

int main(void)
{
	struct ae_tick_sample before, now;
	char text[256];

	/* the rate kept, and no rate from nothing */
	CHECK(ae_tick_rate(3600, 60.0) == 60.0);
	CHECK(ae_tick_rate(3600, 0.0) == 0.0);
	CHECK(ae_tick_rate(0, 60.0) == 0.0);
	CHECK(ae_tick_rate(1800, 60.0) != 60.0);

	/* a thread's share of a core: 30 s of CPU in 60 s is 50 %; a step back or no time is 0 */
	CHECK(ae_tick_cpu_percent(10.0, 40.0, 60.0) == 50.0);
	CHECK(ae_tick_cpu_percent(10.0, 40.0, 60.0) != 30.0);
	CHECK(ae_tick_cpu_percent(40.0, 10.0, 60.0) == 0.0);
	CHECK(ae_tick_cpu_percent(10.0, 40.0, 0.0) == 0.0);

	/* the line: main named, workers by name, busiest first, the ones under 1 % left out */
	memset(&before, 0, sizeof(before));
	memset(&now, 0, sizeof(now));
	before.wall_s = 100.0;
	now.wall_s = 160.0;
	before.main_tid = now.main_tid = 500;
	now.frames = 3594;
	now.slow = 3;
	now.longest_ms = 21.44f;
	now.target_hz = 60;
	thread(&before, 500, "halo", 10.0);
	thread(&before, 501, "net", 1.0);
	thread(&before, 502, "idle", 0.5);
	thread(&now, 502, "idle", 0.5);
	thread(&now, 501, "net", 7.0);
	thread(&now, 500, "halo", 34.0);
	thread(&now, 503, "new", 3.0);
	ae_tick_health_format(text, sizeof(text), &before, &now);
	CHECK(strstr(text, "tick=59.9/60Hz") != NULL);
	CHECK(strstr(text, "slow=3") != NULL);
	CHECK(strstr(text, "worst=21.4ms") != NULL);
	CHECK(strstr(text, " main=40%") != NULL);
	CHECK(strstr(text, " net=10%") != NULL);
	CHECK(strstr(text, " new=5%") != NULL);
	CHECK(strstr(text, "idle=") == NULL);
	CHECK(strstr(text, "halo=") == NULL);
	CHECK(strstr(text, "main=40%") < strstr(text, "net=10%"));
	CHECK(strstr(text, "throttled") == NULL);

	/* the first line has no previous sample: the tick fields only, no cpu, no throttling */
	ae_tick_health_format(text, sizeof(text), NULL, &now);
	CHECK(strstr(text, "slow=3") != NULL);
	CHECK(strstr(text, "cpu") == NULL);

	/* the busiest few are shown and the rest counted */
	memset(&before, 0, sizeof(before));
	memset(&now, 0, sizeof(now));
	before.wall_s = 0.0;
	now.wall_s = 60.0;
	now.target_hz = 30;
	for (int index = 0; index < 9; index++)
	{
		char name[16];

		snprintf(name, sizeof(name), "w%d", index);
		thread(&before, 10 + index, name, 0.0);
		thread(&now, 10 + index, name, 6.0 + index);
	}
	ae_tick_health_format(text, sizeof(text), &before, &now);
	CHECK(strstr(text, "w8=") != NULL);
	CHECK(strstr(text, "w3=") != NULL);
	CHECK(strstr(text, "w2=") == NULL);
	CHECK(strstr(text, " +3") != NULL);

	/* an idle server says so */
	now.thread_count = 0;
	thread(&now, 10, "w0", 0.1);
	before.thread_count = 0;
	thread(&before, 10, "w0", 0.0);
	ae_tick_health_format(text, sizeof(text), &before, &now);
	CHECK(strstr(text, " cpu idle") != NULL);

	/* throttling: the minute's difference, only when both samples read it */
	before.cgroup_known = now.cgroup_known = 1;
	before.throttled_n = 10;
	now.throttled_n = 14;
	before.throttled_us = 1000000;
	now.throttled_us = 1250000;
	ae_tick_health_format(text, sizeof(text), &before, &now);
	CHECK(strstr(text, "throttled=4/250ms") != NULL);
	CHECK(strstr(text, "throttled=14/") == NULL);
	before.cgroup_known = 0;
	ae_tick_health_format(text, sizeof(text), &before, &now);
	CHECK(strstr(text, "throttled") == NULL);
	/* (a counter that went back, a cgroup that changed, is not a difference) */
	before.cgroup_known = 1;
	before.throttled_n = 20;
	ae_tick_health_format(text, sizeof(text), &before, &now);
	CHECK(strstr(text, "throttled") == NULL);

	/* a small buffer is cut and terminated, never overrun */
	{
		char small[12];

		memset(small, 'x', sizeof(small));
		ae_tick_health_format(small, sizeof(small), &before, &now);
		CHECK(small[sizeof(small) - 1] == 0 || strlen(small) < sizeof(small));
		CHECK(strlen(small) < sizeof(small));
		CHECK(ae_tick_health_format(small, 0, &before, &now) == 0);
	}

	if (failures)
		return 1;
	printf("ae_tick_health_rules_test: ok\n");
	return 0;
}
