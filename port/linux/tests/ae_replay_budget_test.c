/* The recorder's disk budget as network_replay.c runs it (ae_replay_budget.inc, included whole): over a fake replays folder,
the oldest recordings that are not KEPT go over the count and the budget, a KEPT recording and a file that is not the recorder's
stay, a recording does not start under the disk reserve, and one being written stops at the reserve or the budget. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AE_REPLAY_BUDGET_TEST 1
#define REPLAY_BUDGET_LOG(...) do { snprintf(logged, sizeof(logged), __VA_ARGS__); logs++; } while (0)
static char logged[300];
static int logs;

static int failures;
static long checks;
#define CHECK(c) do { checks++; if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

#define MB (1024ULL * 1024ULL)
#define FAKE_MOST 64

/* the fake folder: names and sizes */
static struct { char name[128]; unsigned long long bytes; int used; } fake[FAKE_MOST];
static int fake_cursor;

static void fake_clear(void)
{
	memset(fake, 0, sizeof(fake));
	logs = 0;
}

static void fake_add(const char *name, unsigned long long bytes)
{
	int index;

	for (index = 0; index < FAKE_MOST; index++)
	{
		if (!fake[index].used)
		{
			snprintf(fake[index].name, sizeof(fake[index].name), "%s", name);
			fake[index].bytes = bytes;
			fake[index].used = 1;
			return;
		}
	}
	abort();
}

static int fake_has(const char *name)
{
	int index;

	for (index = 0; index < FAKE_MOST; index++)
		if (fake[index].used && !strcmp(fake[index].name, name))
			return 1;
	return 0;
}

#include "posix.h"

void network_replay_folder(char *path, long size) { snprintf(path, (size_t)size, "fake"); }

void *posix_directory_open(const char *path) { (void)path; fake_cursor = 0; return &fake_cursor; }
int posix_directory_next(void *directory, char *name, posix_ulong name_size)
{
	(void)directory;
	while (fake_cursor < FAKE_MOST)
	{
		int index = fake_cursor++;

		if (fake[index].used)
		{
			snprintf(name, name_size, "%s", fake[index].name);
			return 1;
		}
	}
	return 0;
}
void posix_directory_close(void *directory) { (void)directory; }
int posix_stat(const char *path, struct posix_file_information *information)
{
	int index;

	if (strncmp(path, "fake/", 5))
		return -1;
	for (index = 0; index < FAKE_MOST; index++)
	{
		if (fake[index].used && !strcmp(path + 5, fake[index].name))
		{
			memset(information, 0, sizeof(*information));
			information->size_low = (posix_ulong)(fake[index].bytes & 0xFFFFFFFFULL);
			information->size_high = (posix_ulong)(fake[index].bytes >> 32);
			return 0;
		}
	}
	return -1;
}
int posix_disk_space(const char *path, posix_ulong *free_low, posix_ulong *free_high, posix_ulong *total_low,
	posix_ulong *total_high)
{
	(void)path; (void)free_low; (void)free_high; (void)total_low; (void)total_high;
	return -1;
}
int platform_remove_host(char const *path)
{
	int index;

	for (index = 0; index < FAKE_MOST; index++)
	{
		if (fake[index].used && !strncmp(path, "fake/", 5) && !strcmp(path + 5, fake[index].name))
		{
			fake[index].used = 0;
			return 0;
		}
	}
	return -1;
}
FILE *platform_fopen_host(char const *path, char const *mode)
{
	(void)mode;
	if (strncmp(path, "fake/", 5))
		return NULL;
	fake_add(path + 5, 0);
	return tmpfile();
}

#include "../game/ae_replay_budget.inc"

static void recording(int index, unsigned long long bytes)
{
	char name[64];

	snprintf(name, sizeof(name), "20261201-1200%02d_bloodgulch.ocreplay", index);
	fake_add(name, bytes);
}

static const char *name_of(int index)
{
	static char name[64];

	snprintf(name, sizeof(name), "20261201-1200%02d_bloodgulch.ocreplay", index);
	return name;
}

static void test_over_budget_oldest_goes(void)
{
	int index;

	fake_clear();
	for (index = 1; index <= 5; index++)
		recording(index, 500 * MB);
	/* 2500 MB held, a budget of 2000 with 16 MB coming: the two oldest go (1500 + 16 fits) */
	CHECK(replay_budget_make_room(30, 2000, 16 * MB) == 2);
	CHECK(!fake_has(name_of(1)) && !fake_has(name_of(2)) && fake_has(name_of(3)) && fake_has(name_of(4)) && fake_has(name_of(5)));
	CHECK(logs == 1 && strstr(logged, "2 old recordings removed"));
	/* under the budget: nothing goes and nothing is said */
	logs = 0;
	CHECK(replay_budget_make_room(30, 2000, 16 * MB) == 0 && logs == 0);
}

static void test_over_count_oldest_goes(void)
{
	int index;

	fake_clear();
	for (index = 1; index <= 6; index++)
		recording(index, 1 * MB);
	/* at most 4 with the new one: three remain, the three oldest go */
	CHECK(replay_budget_make_room(4, 2000, 16 * MB) == 3);
	CHECK(!fake_has(name_of(3)) && fake_has(name_of(4)) && fake_has(name_of(6)));
	/* the setting 0 (which had kept every recording) is the count cap's most, not one */
	CHECK(replay_budget_make_room(0, 2000, 16 * MB) == 0 && fake_has(name_of(4)));
}

static void test_kept_stays(void)
{
	int index;

	fake_clear();
	for (index = 1; index <= 5; index++)
		recording(index, 500 * MB);
	CHECK(!network_replay_kept(name_of(1)));
	CHECK(network_replay_keep(name_of(1), 1) && network_replay_kept(name_of(1)));
	CHECK(fake_has("20261201-120001_bloodgulch.ocreplay.keep"));
	/* the oldest is KEPT: neither counted nor removed, so the next two oldest go instead */
	CHECK(replay_budget_make_room(30, 2000, 16 * MB) == 1);
	CHECK(fake_has(name_of(1)) && !fake_has(name_of(2)) && fake_has(name_of(3)));
	/* a count cap of 2 with the new one: one remains, the KEPT one besides it */
	CHECK(replay_budget_make_room(2, 2000, 16 * MB) == 2 && fake_has(name_of(1)) && !fake_has(name_of(3)) &&
		!fake_has(name_of(4)) && fake_has(name_of(5)));
	/* unmarking: the recording is the oldest again */
	CHECK(network_replay_keep(name_of(1), 0) && !network_replay_kept(name_of(1)));
	CHECK(replay_budget_make_room(1, 2000, 16 * MB) == 2 && !fake_has(name_of(1)));
	CHECK(!network_replay_keep("notes.txt", 1) && !network_replay_keep("../x.ocreplay", 1));
}

static void test_other_files_stay(void)
{
	fake_clear();
	recording(1, 3000 * MB);
	fake_add("holiday.ocreplay", 3000 * MB);
	fake_add("readme.txt", 3000 * MB);
	/* only the recorder's own file (a time stamp name) is a candidate */
	CHECK(replay_budget_make_room(30, 2000, 16 * MB) == 1);
	CHECK(!fake_has(name_of(1)) && fake_has("holiday.ocreplay") && fake_has("readme.txt"));
}

static void test_budget_setting_bounds(void)
{
	fake_clear();
	recording(1, 60 * MB);
	recording(2, 60 * MB);
	/* a budget of 1 MB is the least, 100: the two (120) do not fit with the next one's 16 */
	CHECK(replay_budget_make_room(30, 1, 16 * MB) == 1 && !fake_has(name_of(1)) && fake_has(name_of(2)));
}

static void test_disk_reserve(void)
{
	unsigned long long budget = 2000 * MB;

	/* a recording is refused under the reserve (1024 MB), and one being written stops there */
	CHECK(!ae_replay_disk_allows(1023 * MB) && ae_replay_disk_allows(1024 * MB));
	CHECK(replay_budget_stop_reason(10 * MB, budget, 5000 * MB) == NULL);
	CHECK(replay_budget_stop_reason(10 * MB, budget, 1023 * MB) && strstr(replay_budget_stop_reason(10 * MB, budget, 1023 * MB), "reserve"));
	/* a disk that cannot be read has no room assumed */
	CHECK(replay_budget_free("fake") == 0 && replay_budget_stop_reason(1, budget, replay_budget_free("fake")));
}

static void test_budget_stops_the_recording(void)
{
	unsigned long long budget = 2000 * MB;

	/* the header counts: a stream of the budget less the header is the last that fits */
	CHECK(replay_budget_stop_reason(budget - AE_REPLAY_HEADER_SIZE, budget, 5000 * MB) == NULL);
	CHECK(replay_budget_stop_reason(budget - AE_REPLAY_HEADER_SIZE + 1, budget, 5000 * MB) &&
		strstr(replay_budget_stop_reason(budget, budget, 5000 * MB), "network.replays_budget_mb"));
	/* the disk's reason comes first when both hold */
	CHECK(strstr(replay_budget_stop_reason(budget, budget, 1 * MB), "reserve"));
}

int main(void)
{
	test_over_budget_oldest_goes();
	test_over_count_oldest_goes();
	test_kept_stays();
	test_other_files_stay();
	test_budget_setting_bounds();
	test_disk_reserve();
	test_budget_stops_the_recording();
	printf("%ld checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
