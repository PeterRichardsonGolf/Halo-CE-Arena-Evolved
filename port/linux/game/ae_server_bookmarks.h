/*
AE_SERVER_BOOKMARKS.H

SAVED and RECENT servers of the SERVER BROWSER (ae_server_bookmarks.c; ae_screen_browser.c): the servers a player kept
(SAVED: 20 at most, oldest first, a server's place never moves) and the last 10 the profile joined (RECENT: newest first,
the screen shows 5 of them, none that SAVED holds). A server is its id: the AE master's "host:port" when the listing
has one, else "key:" and the first 32 hex digits of its invite. Each entry keeps what the browser last saw of the
server (name, map, gametype, players, maximum) so a server that is not listed now still has a row. A remove can be
undone for AE_BM_UNDO_MS. Pure C, no engine includes (unit test: port/linux/tests/ae_server_bookmarks_test.c, under
the sanitizers).

The file, one profile's (saved-servers-<profile>.txt in the save root's private folder, ae_glue_server_bookmarks.h):

	# AE saved servers
	server = 203.0.113.9:5160 | AE #2 BTB | TIMBERLAND | TEAM SLAYER | 6/32 | 1796600000 | 1796650000
	recent = key:0f0e... | mcc.haloae.com | 26 | TEAM SLAYER | 0/8 | 1796650100 | 1796650100

server lines are SAVED in order (time saved, time last seen), recent lines RECENT newest first (time joined, time last
seen). A line of no known kind refuses the file whole (the glue keeps it aside as <file>.bad); a line with a bad id or
a missing field is dropped.
*/

#ifndef __AE_SERVER_BOOKMARKS_H
#define __AE_SERVER_BOOKMARKS_H

enum
{
	AE_BM_SAVED_MAX = 20, AE_BM_RECENT_KEPT = 10, AE_BM_RECENT_SHOWN = 5,
	AE_BM_ID = 96, AE_BM_NAME = 48, AE_BM_MAP = 64, AE_BM_TYPE = 24,
	/* the undo window of a remove, ms */
	AE_BM_UNDO_MS = 5000,
	AE_BM_TEXT = (AE_BM_SAVED_MAX + AE_BM_RECENT_KEPT) * 320 + 128
};

struct ae_bm_entry
{
	char id[AE_BM_ID], name[AE_BM_NAME], map[AE_BM_MAP], type[AE_BM_TYPE];
	short players, maximum;
	long when, seen;                  /* unix time saved (RECENT: joined), and last seen in a listing */
};

struct ae_bm
{
	short saved_count, recent_count;
	struct ae_bm_entry saved[AE_BM_SAVED_MAX], recent[AE_BM_RECENT_KEPT];
	/* the last remove, for undo: its entry, its place, when (ms), valid */
	struct ae_bm_entry undo_entry;
	short undo_index;
	unsigned long undo_at;
	int undo_valid;
};

enum ae_bm_result { AE_BM_FULL = -2, AE_BM_BAD = -1, AE_BM_NOTHING = 0, AE_BM_DONE = 1 };

void ae_bm_init(struct ae_bm *bm);
/* a file's text read (the lists made empty first): 1 taken, 0 refused (the lists are then empty) */
int ae_bm_read(struct ae_bm *bm, const char *text);
/* the file's text into buffer: its length, or -1 when it does not fit */
long ae_bm_write(struct ae_bm const *bm, char *buffer, long size);

/* an id as the file keeps it: 1 to AE_BM_ID - 1 printable characters, no '|', no space at either end */
int ae_bm_id_valid(const char *id);
/* an id from a listing's address and invite ("" none): the address, else "key:" and the invite's first 32 characters;
"" when the listing has neither */
void ae_bm_id_make(const char *address, const char *invite, char *id, int size);

/* where an id is in SAVED / RECENT (-1: not there) */
short ae_bm_saved_find(struct ae_bm const *bm, const char *id);
short ae_bm_recent_find(struct ae_bm const *bm, const char *id);

/* a server saved, last in SAVED: AE_BM_DONE, AE_BM_NOTHING (there already), AE_BM_FULL (20 held), AE_BM_BAD (the id) */
int ae_bm_save(struct ae_bm *bm, struct ae_bm_entry const *entry);
/* a server taken out of SAVED, kept for undo: AE_BM_DONE, AE_BM_NOTHING (not there) */
int ae_bm_remove(struct ae_bm *bm, const char *id, unsigned long now);
/* the last remove put back where it was, within AE_BM_UNDO_MS of it: AE_BM_DONE, AE_BM_NOTHING (none or too late),
AE_BM_FULL (SAVED holds 20 now); the saved entry is copied to out when given */
int ae_bm_undo(struct ae_bm *bm, unsigned long now, struct ae_bm_entry *out);
/* whether a remove can still be undone */
int ae_bm_can_undo(struct ae_bm const *bm, unsigned long now);

/* a server joined: first in RECENT, its older entry dropped, the 11th gone; AE_BM_DONE, AE_BM_BAD */
int ae_bm_recent_add(struct ae_bm *bm, struct ae_bm_entry const *entry);
/* RECENT's entries to show: newest first, none that SAVED holds, up to AE_BM_RECENT_SHOWN; indices into recent */
short ae_bm_recent_shown(struct ae_bm const *bm, short *indices);

/* what the browser sees of a server now, copied into its SAVED and RECENT entries (name, map, gametype, players,
maximum, last seen); 1 when a shown field changed (the file wants writing) */
int ae_bm_refresh(struct ae_bm *bm, struct ae_bm_entry const *seen);

/* "just now", "5 minutes ago", "3 hours ago", "2 days ago" for a time before now */
void ae_bm_age_text(long now, long then, char *text, int size);

#endif
