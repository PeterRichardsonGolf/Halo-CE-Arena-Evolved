/*
AE_GLUE_SERVER_BOOKMARKS.C

SAVED and RECENT servers on disk. See ae_glue_server_bookmarks.h.
*/

#include <stdio.h>
#include <string.h>

#include "cseries.h"
#include "interface/player_ui.h"
#include "../src/ae_private_files.h"
#include "ae_glue_profiles.h"
#include "ae_glue_server_bookmarks.h"

void platform_log(char const *format, ...);

static struct
{
	struct ae_bm bm;
	char file[48];
	/* the profile read: its index (NONE: a guest's or no profile's, kept in memory only) */
	long profile;
	int read;
	char text[AE_BM_TEXT];
} store;

static long profile_now(void)
{
	long index;

	ae_profile_player1_ensure();
	index = player_ui_get_active_player_profile_index(0);
	return ae_profile_is_guest(0) ? NONE : index;
}

struct ae_bm *ae_bookmarks(void)
{
	long profile = profile_now(), length;

	if (store.read && store.profile == profile)
		return &store.bm;
	store.read = 1;
	store.profile = profile;
	store.file[0] = 0;
	ae_bm_init(&store.bm);
	if (profile == NONE)
	{
		platform_log("ae browser: no profile: saved servers kept for this session only");
		return &store.bm;
	}
	snprintf(store.file, sizeof(store.file), "saved-servers-%08lx.txt", (unsigned long)profile);
	length = ae_private_file_read(store.file, store.text, sizeof(store.text));
	if (length < 0 && length != -2)
		platform_log("ae browser: %s: none yet", store.file);
	else if (length == -2 || !ae_bm_read(&store.bm, store.text))
	{
		ae_bm_init(&store.bm);
		if (ae_private_file_set_aside(store.file))
			platform_log("ae browser: %s refused: kept as %s.bad, a fresh one started", store.file, store.file);
		else
			platform_log("ae browser: %s refused (not kept aside), a fresh one started", store.file);
	}
	else
		platform_log("ae browser: %s: %d saved, %d recent", store.file, store.bm.saved_count, store.bm.recent_count);
	return &store.bm;
}

int ae_bookmarks_save(void)
{
	long length;

	if (!store.read || !store.file[0])
		return 1;
	length = ae_bm_write(&store.bm, store.text, sizeof(store.text));
	if (length < 0 || !ae_private_file_write(store.file, store.text, length))
	{
		platform_log("ae browser: %s could not be written", store.file);
		return 0;
	}
	return 1;
}

char const *ae_bookmarks_file(void)
{
	return store.file;
}
