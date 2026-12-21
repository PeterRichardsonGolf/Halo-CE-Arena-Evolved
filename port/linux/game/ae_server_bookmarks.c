/*
AE_SERVER_BOOKMARKS.C

SAVED and RECENT servers. See ae_server_bookmarks.h.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ae_server_bookmarks.h"

enum { LINE = 512, FIELDS = 7 };

int ae_bm_id_valid(const char *id)
{
	size_t length = id ? strlen(id) : 0, index;

	if (!length || length >= AE_BM_ID || id[0] == ' ' || id[length - 1] == ' ')
		return 0;
	for (index = 0; index < length; index++)
	{
		if ((unsigned char)id[index] < 0x20 || (unsigned char)id[index] > 0x7E || id[index] == '|')
			return 0;
	}
	return 1;
}

void ae_bm_id_make(const char *address, const char *invite, char *id, int size)
{
	if (!id || size <= 0)
		return;
	id[0] = 0;
	if (address && address[0])
		snprintf(id, (size_t)size, "%s", address);
	else if (invite && strlen(invite) >= 32)
		snprintf(id, (size_t)size, "key:%.32s", invite);
	if (!ae_bm_id_valid(id))
		id[0] = 0;
}

void ae_bm_init(struct ae_bm *bm)
{
	if (bm)
		memset(bm, 0, sizeof(*bm));
}

/* a field as the file keeps it: no '|', no control characters, no line end (a name may hold them) */
static void field_copy(char *to, size_t size, const char *from)
{
	size_t length = 0;

	for (; from && *from && length + 1 < size; from++)
	{
		unsigned char c = (unsigned char)*from;

		to[length++] = c == '|' ? '/' : c < 0x20 ? ' ' : (char)c;
	}
	to[length] = 0;
	while (length && to[length - 1] == ' ')
		to[--length] = 0;
}

static void entry_clean(struct ae_bm_entry *to, struct ae_bm_entry const *from)
{
	memset(to, 0, sizeof(*to));
	snprintf(to->id, sizeof(to->id), "%s", from->id);
	field_copy(to->name, sizeof(to->name), from->name);
	field_copy(to->map, sizeof(to->map), from->map);
	field_copy(to->type, sizeof(to->type), from->type);
	to->players = from->players;
	to->maximum = from->maximum;
	to->when = from->when;
	to->seen = from->seen;
}

short ae_bm_saved_find(struct ae_bm const *bm, const char *id)
{
	short index;

	for (index = 0; bm && id && index < bm->saved_count; index++)
	{
		if (!strcmp(bm->saved[index].id, id))
			return index;
	}
	return -1;
}

short ae_bm_recent_find(struct ae_bm const *bm, const char *id)
{
	short index;

	for (index = 0; bm && id && index < bm->recent_count; index++)
	{
		if (!strcmp(bm->recent[index].id, id))
			return index;
	}
	return -1;
}

int ae_bm_save(struct ae_bm *bm, struct ae_bm_entry const *entry)
{
	if (!bm || !entry || !ae_bm_id_valid(entry->id))
		return AE_BM_BAD;
	if (ae_bm_saved_find(bm, entry->id) >= 0)
		return AE_BM_NOTHING;
	if (bm->saved_count >= AE_BM_SAVED_MAX)
		return AE_BM_FULL;
	entry_clean(&bm->saved[bm->saved_count++], entry);
	return AE_BM_DONE;
}

int ae_bm_remove(struct ae_bm *bm, const char *id, unsigned long now)
{
	short at = ae_bm_saved_find(bm, id);

	if (at < 0)
		return AE_BM_NOTHING;
	bm->undo_entry = bm->saved[at];
	bm->undo_index = at;
	bm->undo_at = now;
	bm->undo_valid = 1;
	memmove(&bm->saved[at], &bm->saved[at + 1], sizeof(bm->saved[0]) * (size_t)(bm->saved_count - at - 1));
	bm->saved_count--;
	memset(&bm->saved[bm->saved_count], 0, sizeof(bm->saved[0]));
	return AE_BM_DONE;
}

int ae_bm_can_undo(struct ae_bm const *bm, unsigned long now)
{
	return bm && bm->undo_valid && now - bm->undo_at <= (unsigned long)AE_BM_UNDO_MS;
}

int ae_bm_undo(struct ae_bm *bm, unsigned long now, struct ae_bm_entry *out)
{
	short at;

	if (!ae_bm_can_undo(bm, now))
	{
		if (bm)
			bm->undo_valid = 0;
		return AE_BM_NOTHING;
	}
	/* (saved again by hand in the meantime: that entry stays, the undo is spent) */
	if (ae_bm_saved_find(bm, bm->undo_entry.id) >= 0)
	{
		bm->undo_valid = 0;
		return AE_BM_NOTHING;
	}
	if (bm->saved_count >= AE_BM_SAVED_MAX)
		return AE_BM_FULL;
	at = bm->undo_index;
	if (at > bm->saved_count)
		at = bm->saved_count;
	memmove(&bm->saved[at + 1], &bm->saved[at], sizeof(bm->saved[0]) * (size_t)(bm->saved_count - at));
	bm->saved[at] = bm->undo_entry;
	bm->saved_count++;
	bm->undo_valid = 0;
	if (out)
		*out = bm->saved[at];
	return AE_BM_DONE;
}

int ae_bm_recent_add(struct ae_bm *bm, struct ae_bm_entry const *entry)
{
	struct ae_bm_entry clean;
	short index, kept;

	if (!bm || !entry || !ae_bm_id_valid(entry->id))
		return AE_BM_BAD;
	entry_clean(&clean, entry);
	for (index = 0, kept = 0; index < bm->recent_count; index++)
	{
		if (!strcmp(bm->recent[index].id, clean.id))
			continue;
		bm->recent[kept++] = bm->recent[index];
	}
	if (kept >= AE_BM_RECENT_KEPT)
		kept = AE_BM_RECENT_KEPT - 1;
	memmove(&bm->recent[1], &bm->recent[0], sizeof(bm->recent[0]) * (size_t)kept);
	bm->recent[0] = clean;
	bm->recent_count = (short)(kept + 1);
	for (index = bm->recent_count; index < AE_BM_RECENT_KEPT; index++)
		memset(&bm->recent[index], 0, sizeof(bm->recent[0]));
	return AE_BM_DONE;
}

short ae_bm_recent_shown(struct ae_bm const *bm, short *indices)
{
	short index, count = 0;

	for (index = 0; bm && indices && index < bm->recent_count && count < AE_BM_RECENT_SHOWN; index++)
	{
		if (ae_bm_saved_find(bm, bm->recent[index].id) < 0)
			indices[count++] = index;
	}
	return count;
}

static int entry_refresh(struct ae_bm_entry *entry, struct ae_bm_entry const *seen)
{
	struct ae_bm_entry clean;
	int changed;

	entry_clean(&clean, seen);
	changed = strcmp(entry->name, clean.name) || strcmp(entry->map, clean.map) || strcmp(entry->type, clean.type) ||
		entry->players != clean.players || entry->maximum != clean.maximum;
	snprintf(entry->name, sizeof(entry->name), "%s", clean.name);
	snprintf(entry->map, sizeof(entry->map), "%s", clean.map);
	snprintf(entry->type, sizeof(entry->type), "%s", clean.type);
	entry->players = clean.players;
	entry->maximum = clean.maximum;
	entry->seen = clean.seen;
	return changed;
}

int ae_bm_refresh(struct ae_bm *bm, struct ae_bm_entry const *seen)
{
	short at;
	int changed = 0;

	if (!bm || !seen)
		return 0;
	at = ae_bm_saved_find(bm, seen->id);
	if (at >= 0)
		changed |= entry_refresh(&bm->saved[at], seen);
	at = ae_bm_recent_find(bm, seen->id);
	if (at >= 0)
		changed |= entry_refresh(&bm->recent[at], seen);
	return changed;
}

/* ---------- the file */

/* a line's text (LF or CRLF) trimmed at both ends; NULL at the text's end */
static const char *next_line(const char *text, char *line)
{
	size_t length = 0, start = 0;

	if (!*text)
		return NULL;
	while (*text && *text != '\n')
	{
		if (length < LINE - 1)
			line[length++] = *text;
		text++;
	}
	if (*text == '\n')
		text++;
	while (length && (line[length - 1] == '\r' || line[length - 1] == ' ' || line[length - 1] == '\t'))
		length--;
	line[length] = 0;
	while (line[start] == ' ' || line[start] == '\t')
		start++;
	if (start)
		memmove(line, line + start, length - start + 1);
	return text;
}

/* a part of a line trimmed in place: its start */
static char *trimmed(char *from, char *to)
{
	while (from < to && (*from == ' ' || *from == '\t'))
		from++;
	while (to > from && (to[-1] == ' ' || to[-1] == '\t'))
		to--;
	*to = 0;
	return from;
}

/* a line's fields after its "=": FIELDS of them split at '|', trimmed; 1 when all are there */
static int fields_split(char *body, char *fields[FIELDS])
{
	int count = 0;
	char *from = body;

	while (count < FIELDS)
	{
		char *bar = strchr(from, '|');

		if (count == FIELDS - 1 || !bar)
		{
			fields[count++] = trimmed(from, from + strlen(from));
			break;
		}
		fields[count++] = trimmed(from, bar);
		from = bar + 1;
	}
	return count == FIELDS;
}

static int entry_from_fields(struct ae_bm_entry *entry, char *fields[FIELDS])
{
	char *slash;
	char *end;

	if (!ae_bm_id_valid(fields[0]) || !fields[1][0])
		return 0;
	memset(entry, 0, sizeof(*entry));
	snprintf(entry->id, sizeof(entry->id), "%s", fields[0]);
	field_copy(entry->name, sizeof(entry->name), fields[1]);
	field_copy(entry->map, sizeof(entry->map), fields[2]);
	field_copy(entry->type, sizeof(entry->type), fields[3]);
	slash = strchr(fields[4], '/');
	if (!slash)
		return 0;
	entry->players = (short)strtol(fields[4], &end, 10);
	entry->maximum = (short)strtol(slash + 1, NULL, 10);
	entry->when = strtol(fields[5], &end, 10);
	if (*end)
		return 0;
	entry->seen = strtol(fields[6], &end, 10);
	return *end == 0;
}

int ae_bm_read(struct ae_bm *bm, const char *text)
{
	char line[LINE];
	struct ae_bm read;

	ae_bm_init(bm);
	if (!bm || !text)
		return 0;
	ae_bm_init(&read);
	if (!strncmp(text, "\xEF\xBB\xBF", 3))
		text += 3;
	while ((text = next_line(text, line)) != NULL)
	{
		char *equals, *key, *fields[FIELDS];
		struct ae_bm_entry entry;

		if (!line[0] || line[0] == '#')
			continue;
		equals = strchr(line, '=');
		if (!equals)
			return 0;
		key = trimmed(line, equals);
		if (strcmp(key, "server") && strcmp(key, "recent"))
			return 0;
		if (!fields_split(equals + 1, fields) || !entry_from_fields(&entry, fields))
			continue;
		if (!strcmp(key, "server"))
		{
			if (read.saved_count < AE_BM_SAVED_MAX && ae_bm_saved_find(&read, entry.id) < 0)
				read.saved[read.saved_count++] = entry;
		}
		else if (read.recent_count < AE_BM_RECENT_KEPT && ae_bm_recent_find(&read, entry.id) < 0)
			read.recent[read.recent_count++] = entry;
	}
	*bm = read;
	return 1;
}

static int line_write(char *buffer, long size, long *length, const char *key, struct ae_bm_entry const *entry)
{
	int written = snprintf(buffer + *length, (size_t)(size - *length), "%s = %s | %s | %s | %s | %d/%d | %ld | %ld\n", key,
		entry->id, entry->name, entry->map, entry->type, entry->players, entry->maximum, entry->when, entry->seen);

	if (written < 0 || written >= size - *length)
		return 0;
	*length += written;
	return 1;
}

long ae_bm_write(struct ae_bm const *bm, char *buffer, long size)
{
	long length;
	short index;

	if (!bm || !buffer || size <= 0)
		return -1;
	length = snprintf(buffer, (size_t)size, "# AE saved servers\n");
	if (length < 0 || length >= size)
		return -1;
	for (index = 0; index < bm->saved_count; index++)
	{
		if (!line_write(buffer, size, &length, "server", &bm->saved[index]))
			return -1;
	}
	for (index = 0; index < bm->recent_count; index++)
	{
		if (!line_write(buffer, size, &length, "recent", &bm->recent[index]))
			return -1;
	}
	return length;
}

void ae_bm_age_text(long now, long then, char *text, int size)
{
	long seconds = now - then;

	if (!text || size <= 0)
		return;
	if (seconds < 90)
		snprintf(text, (size_t)size, "just now");
	else if (seconds < 3600)
		snprintf(text, (size_t)size, "%ld minutes ago", (seconds + 30) / 60);
	else if (seconds < 86400)
		snprintf(text, (size_t)size, "%ld hour%s ago", seconds / 3600, seconds / 3600 == 1 ? "" : "s");
	else
		snprintf(text, (size_t)size, "%ld day%s ago", seconds / 86400, seconds / 86400 == 1 ? "" : "s");
}
