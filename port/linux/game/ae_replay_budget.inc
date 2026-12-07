/*
AE_REPLAY_BUDGET.INC

Included by network_replay.c (one hook line, after the recorder's statics): the replays folder's budget, the disk reserve and the
KEPT mark on the recorder (ae_replay_budget.h). The rules are ae_replay_rules.c's (which files go, whether the disk has
room); this reads the folder and acts. Under AE_REPLAY_BUDGET_TEST (port/linux/tests/ae_replay_budget_test.c) only the part that
reads and removes files is built, over a fake folder.
*/

#include <stdio.h>
#include <string.h>
#include "../src/posix.h"
#include "ae_replay_rules.h"
#include "ae_replay_budget.h"

#ifndef REPLAY_BUDGET_LOG
#define REPLAY_BUDGET_LOG(...) error(_error_log, __VA_ARGS__)
#endif
/* the most recordings one look at the folder holds (as the Theater's list does) */
#define REPLAY_BUDGET_FOLDER_MOST 256
#define REPLAY_BUDGET_PATH_SIZE 512

static int replay_budget_marker_path(char const *name, char *path, long size)
{
	char marker[AE_REPLAY_NAME_SIZE + 8];
	char folder[REPLAY_BUDGET_PATH_SIZE];

	if (!ae_replay_keep_marker(name, marker, sizeof(marker)))
		return 0;
	network_replay_folder(folder, sizeof(folder));
	return (long)snprintf(path, (size_t)size, "%s/%s", folder, marker) < size;
}

int network_replay_kept(char const *name)
{
	char path[REPLAY_BUDGET_PATH_SIZE + AE_REPLAY_NAME_SIZE + 8];
	struct posix_file_information information;

	return replay_budget_marker_path(name, path, sizeof(path)) && posix_stat(path, &information) == 0;
}

int network_replay_keep(char const *name, int on)
{
	char path[REPLAY_BUDGET_PATH_SIZE + AE_REPLAY_NAME_SIZE + 8];
	FILE *file;

	if (!replay_budget_marker_path(name, path, sizeof(path)))
		return 0;
	if (!on)
		return platform_remove_host(path) == 0 || !network_replay_kept(name);
	file = platform_fopen_host(path, "wb");
	if (!file)
		return 0;
	fclose(file);
	return 1;
}

/* the folder's recordings over the caps removed, the oldest of the recorder's own that are not KEPT first, with room for one of
incoming_bytes; how many were removed. kept and budget_mb are the settings' values (bounded here). */
static int replay_budget_make_room(long kept, long budget_mb, unsigned long long incoming_bytes)
{
	static char names[REPLAY_BUDGET_FOLDER_MOST][AE_REPLAY_NAME_SIZE];
	static struct ae_replay_file files[REPLAY_BUDGET_FOLDER_MOST];
	static int picked[REPLAY_BUDGET_FOLDER_MOST];
	unsigned long long budget_bytes = (unsigned long long)ae_replay_budget_mb(budget_mb) * 1024ULL * 1024ULL;
	char folder[REPLAY_BUDGET_PATH_SIZE];
	char name[256];
	void *directory;
	int count = 0, picks, index, removed = 0;

	network_replay_folder(folder, sizeof(folder));
	directory = posix_directory_open(folder);
	while (directory && count < REPLAY_BUDGET_FOLDER_MOST && posix_directory_next(directory, name, sizeof(name)))
	{
		char path[REPLAY_BUDGET_PATH_SIZE + 256];
		struct posix_file_information information;

		if (strlen(name) >= AE_REPLAY_NAME_SIZE || !ae_replay_name_is_own(name) || network_replay_kept(name))
			continue;
		snprintf(path, sizeof(path), "%s/%s", folder, name);
		if (posix_stat(path, &information) != 0 || (information.flags & _posix_file_is_directory))
			continue;
		snprintf(names[count], AE_REPLAY_NAME_SIZE, "%.*s", AE_REPLAY_NAME_SIZE - 1, name);
		files[count].name = names[count];
		files[count].bytes = ((unsigned long long)information.size_high << 32) | information.size_low;
		count++;
	}
	if (directory)
		posix_directory_close(directory);
	/* (0 had kept every recording: the count cap is then the most) */
	picks = ae_replay_pick_removals(files, count, kept <= 0 ? AE_REPLAY_KEPT_MOST : kept, budget_bytes, incoming_bytes,
		picked, REPLAY_BUDGET_FOLDER_MOST);
	for (index = 0; index < picks; index++)
	{
		char path[REPLAY_BUDGET_PATH_SIZE + 256];

		snprintf(path, sizeof(path), "%s/%s", folder, files[picked[index]].name);
		if (platform_remove_host(path) == 0)
			removed++;
	}
	if (picks)
		REPLAY_BUDGET_LOG("replay: %d old recordings removed (network.replays_kept %ld, network.replays_budget_mb %lu)%s",
			removed, kept, (unsigned long)(budget_bytes / (1024ULL * 1024ULL)),
			removed < picks ? ", some could not be" : "");
	return removed;
}

/* the bytes free on the file system holding the folder (0 when it cannot be read: no room is then assumed) */
static unsigned long long replay_budget_free(char const *folder)
{
	posix_ulong free_low, free_high, total_low, total_high;

	if (posix_disk_space(folder, &free_low, &free_high, &total_low, &total_high) != 0)
		return 0;
	return ((unsigned long long)free_high << 32) | free_low;
}

/* why a recording being written stops now, or NULL: the disk under its reserve, or the stream (and the header) past the budget */
static char const *replay_budget_stop_reason(unsigned long long stream_bytes, unsigned long long budget_bytes,
	unsigned long long free_bytes)
{
	if (!ae_replay_disk_allows(free_bytes))
		return "the disk is under its reserve";
	if (AE_REPLAY_HEADER_SIZE + stream_bytes > budget_bytes)
		return "it is larger than network.replays_budget_mb";
	return NULL;
}

#ifndef AE_REPLAY_BUDGET_TEST

/* the recording's budget (the stream's bytes handed to the writer so far, past the header, are replay.budget_stream) */
static unsigned long long replay_budget_limit;

/* (the first hook of replay_prune) the folder made room in; 1: the recorder's own count cap is not run (it would remove KEPT ones) */
static int replay_budget_prune_hook(void)
{
	long kept = config_integer("network.replays_kept"), budget_mb = config_integer("network.replays_budget_mb");

	replay_budget_limit = (unsigned long long)ae_replay_budget_mb(budget_mb) * 1024ULL * 1024ULL;
	replay.budget_stream = 0;
	/* (room for this one: as many as network.replays_kept with it, and a few minutes' bytes under the budget) */
	replay_budget_make_room(kept, budget_mb, 16ULL * 1024ULL * 1024ULL);
	return 1;
}

/* (after the prune of replay_start) whether the disk has room for a recording: if not, it is logged and not started */
static int replay_budget_disk_hook(void)
{
	char folder[REPLAY_BUDGET_PATH_SIZE];

	network_replay_folder(folder, sizeof(folder));
	posix_make_directory(folder);
	if (ae_replay_disk_allows(replay_budget_free(folder)))
		return 1;
	REPLAY_BUDGET_LOG("replay: under %d MB free where %s is: this game is not recorded", AE_REPLAY_DISK_RESERVE_MB, folder);
	return 0;
}

/* (at each flush) a recording at the reserve or the budget is finished and closed whole: its last sync's records and the
stream's end, so it plays to its last tick; 1 when it stopped. The game is not recorded again (replay.considered stays). */
static int replay_budget_stops(void)
{
	char folder[REPLAY_BUDGET_PATH_SIZE];
	char const *reason;
	boolean written;
	long file_size;

	network_replay_folder(folder, sizeof(folder));
	reason = replay_budget_stop_reason(replay.budget_stream, replay_budget_limit, replay_budget_free(folder));
	if (!reason)
		return 0;
	written = replay_deflate(NULL, 0, Z_FINISH) && replay_hand_off();
	deflateEnd(&replay.stream);
	replay_writer_wait();
	written = written && !replay_writer.failed;
	replay_writer.failed = FALSE;
	replay.pending_size = 0;
	file_size = ftell(replay.file);
	fclose(replay.file);
	replay.file = NULL;
	REPLAY_BUDGET_LOG("replay: %s stopped at %ld KB: %s%s", replay.path, file_size / 1024, reason,
		written ? "" : " (its last bytes could not be written)");
	return 1;
}

#endif
