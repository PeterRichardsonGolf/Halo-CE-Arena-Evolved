/* A Tag Injector profile made again from its maps (tag_rebuild.h). */

#include "cseries.h"
#include "cseries/errors.h"
#include "cutscene/cinematics.h"
#include "interface/interface.h"
#include "rasterizer/rasterizer.h"
#include "render/render.h"
#include "tag_files/tag_files.h"
#include "text/draw_string.h"
#include "text/font_group.h"
#include "text/unicode.h"

#include "cev/custom_edition_cache.h"
#include "cev/custom_edition_maps.h"
#include "map_share.h"
#include "mcc_maps.h"
#include "cev/tag_injector.h"
#include "tag_publish.h"
#include "tag_rebuild.h"
#include "profile_pictures.h"
#include "../src/community_net.h"
#include "../src/ae_community_rules.h" /* AE hook */
#include "../src/map_archive.h"
#include "../src/server_json.h"
#include "../src/steam_downloads.h"
#include "../src/port_tag_mp_profiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the C89 build on macOS: its <stdlib.h> declares no strtoull) */
#if defined(__APPLE__)
unsigned long long strtoull(const char *text, char **end, int base);
#endif
#include <xtl.h>

/* port/linux/src/port_tag_profiles.c's (port_tag_profiles.h) */
long port_tag_profiles_scan(void);
long port_tag_profiles_find(char const *folder);
char const *port_tag_profiles_folder(long profile);
long port_tag_profiles_create(char const *name);
long port_tag_profiles_tag_count(long profile);
unsigned long port_tag_profiles_tag_group(long profile, long tag);
char const *port_tag_profiles_tag_name(long profile, long tag);
char const *port_tag_profiles_tag_map(long profile, long tag);
long port_tag_profiles_tag_find_from(long profile, unsigned long group, char const *name, char const *map);
int port_tag_profiles_tag_remove(long profile, long tag);
long port_tag_profiles_tag_add_stock(long profile, unsigned long group, char const *name);
int port_tag_profiles_tag_set_enabled(long profile, long tag, int enabled);
int port_tag_profiles_tag_set_option(long profile, long tag, char const *key, char const *value);
int port_tag_profiles_tag_set_edit(long profile, long tag, char const *key, double value);
int port_tag_profiles_tag_clear_edits(long profile, long tag, char const *prefix);
int port_tag_profiles_tag_fingerprint(long profile, long tag, char *digits, unsigned long size);
int port_tag_profiles_tag_is_stock(long profile, long tag);
int port_tag_profiles_delete(long profile);
char const *port_tag_profiles_owner_id(void);
int port_tag_profiles_identity_adopt(long profile, char const *id, long revision, char const *published);
int port_tag_profiles_downloaded(long profile);
int port_tag_profiles_downloaded_identity(long profile, char const *id, char const *owner, char const *const *authors,
	int author_count, long revision, int unreliable, char const *share);
void port_tag_profiles_downloaded_writes(int allowed);
unsigned long system_milliseconds(void);

/* ---------- constants */

enum
{
	REBUILD_ANSWER_BYTES = 512 * 1024,
	REBUILD_TAGS = 256,
	REBUILD_MAPS = 64,
	REBUILD_EDITS = 4096,
	REBUILD_AUTHORS = 16,
	REBUILD_SETTINGS = 9,
	/* the archive's list waited for this long before its maps are taken as none */
	REBUILD_ARCHIVE_WAIT_MILLISECONDS = 20000,
	/* the Workshop items installed for it, to be removed once its tags are out */
	REBUILD_REMOVALS = 16,
	/* the checklist's rows: a map or Workshop item each, and MCC's shared files */
	REBUILD_UNITS = REBUILD_MAPS + 1,
	/* the Workshop items' sizes waited for this long before the first is
	downloaded (the lightest first) */
	REBUILD_INFO_WAIT_MILLISECONDS = 6000,
	/* the checklist kept up this long once done: every tag made, or not */
	REBUILD_SHOWN_DONE_MILLISECONDS = 3500,
	REBUILD_SHOWN_PARTIAL_MILLISECONDS = 9000,
	/* the multiplayer and campaign rules that come with it, and the most of
	a rules' text (the server's) */
	REBUILD_RULES = 16,
	REBUILD_RULES_TEXT = 64 * 1024,
};

/* what a checklist row is: a map downloaded from the archive, a Workshop
item installed by Steam (its maps), a map here, MCC's shared files, or a
map not to be had */
enum
{
	_unit_archive,
	_unit_workshop,
	_unit_here,
	_unit_shared,
	_unit_missing,
};

/* how a row is going */
enum
{
	_unit_waiting,
	_unit_downloading,
	/* (downloaded, or here: its tags to be taken out) */
	_unit_ready,
	_unit_extracting,
	_unit_done,
	_unit_failed,
	/* (its map not to be had: its tags left out) */
	_unit_skipped,
};

/* where a map is to come from */
enum
{
	_map_source_custom,
	_map_source_mcc,
	_map_source_none,
};

/* where a map is */
enum
{
	_map_looking,
	_map_here,
	_map_archive,
	_map_unavailable,
	_map_workshop_missing,
	_map_done,
	/* (an MCC map not here whose Workshop item Steam installs: signed in) */
	_map_workshop,
};

static char const *const setting_keys[REBUILD_SETTINGS] = { "faction", "type", "class", "custom_type", "hud", "name",
	"pickup", "pickup_text", "third_person" };

/* ---------- structures */

struct rebuild_tag
{
	unsigned long group;
	char path[256];
	char map[64];
	char fingerprint[40];
	short map_index;
	boolean stock;
	boolean enabled;
	char settings[REBUILD_SETTINGS][32];
	boolean made;
	boolean checked;
	boolean differs;
};

struct rebuild_map
{
	short source;
	short state;
	char name[64];
	char file[128];
	char version[12];
	char workshop[24];
	unsigned long long size;
	char path[256];
	/* (downloaded for this, into the file named fetched: only such a file
	is deleted after, never a map that was here before) */
	boolean downloaded;
	char fetched[128];
	/* (its checklist row; an MCC map's Workshop item's title, Steam's) */
	short unit;
	char item_title[64];
	/* (why it is not to be had) */
	char why[120];
};

struct rebuild_unit
{
	short kind;
	short state;
	/* (its map: a Workshop item's first) */
	short map;
	char workshop[24];
	unsigned long long size;
	/* (a Workshop item's size and title asked of Steam: its answer) */
	short info;
	/* (a Workshop item installed before this: never removed after) */
	boolean existed;
	char title[64];
	char detail[120];
	/* (downloaded so far, of 100; NONE for not known) */
	short percent;
	short tags;
	short made;
	char why[160];
};

struct rebuild_edit
{
	short tag;
	char key[48];
	double value;
};

/* a multiplayer or campaign profile's rules published linked to it
(port_tag_mp_profiles.c makes them a profile playing it) */
struct rebuild_rules
{
	char id[40];
	boolean campaign;
	char owner[24];
	long revision;
	/* (malloc'd: rebuild_release frees it) */
	char *text;
};

struct rebuild_job
{
	char id[40];
	char name[64];
	char owner[24];
	long revision;
	char authors[REBUILD_AUTHORS][24];
	int author_count;
	/* its published pictures (profile_pictures.c) */
	char pictures[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short picture_count;
	struct rebuild_tag tags[REBUILD_TAGS];
	short tag_count;
	struct rebuild_map maps[REBUILD_MAPS];
	short map_count;
	struct rebuild_edit edits[REBUILD_EDITS];
	short edit_count;
	struct rebuild_rules rules[REBUILD_RULES];
	short rules_count;
	/* its owner's uploaded files (the server's profile.files): sent at all,
	of which revision, whether that is its revision now (current) and all of
	them stored (complete); offered beside its maps (DOWNLOAD THE TAG
	PROFILE) when both. from_files: that answer taken, they are downloaded
	as they are, not its maps */
	boolean files_sent;
	boolean files_current;
	boolean files_complete;
	long files_revision;
	boolean from_files;
	short files_count;
	double files_bytes;
	char answer[REBUILD_ANSWER_BYTES];
};

/* ---------- globals */

static struct
{
	short state;
	struct rebuild_job *job;
	int ticket;
	/* the profile made into (its folder: indices change as profiles are made) */
	char folder[64];
	boolean into_downloaded;
	boolean keep;
	/* (DOWNLOAD THE TAG PROFILE answered: its uploaded files, not its maps) */
	boolean use_files;
	short cursor;
	unsigned long planning_since;
	char message[200];
	long made;
	/* (the Workshop items installed for it, removed once its tags are out:
	DELETE AFTER; one at a time, Steam's files thread taking each) */
	unsigned long long removals[REBUILD_REMOVALS];
	short removal_count;
	/* the checklist (tag_rebuild_draw): its rows, the one the archive
	downloads and the one Steam installs (NONE), since when it works, when
	it ended and how (some of its tags not made) */
	struct rebuild_unit units[REBUILD_UNITS];
	short unit_count;
	short archive_unit;
	short steam_unit;
	short shared_unit;
	unsigned long working_since;
	unsigned long ended_at;
	boolean shown;
	boolean incomplete;
	char title[64];
	short made_count;
	short tag_total;
	/* (its multiplayer and campaign rules made profiles of) */
	short rules_made;
} rebuild = { _tag_rebuild_idle, NULL, 0, "", FALSE, TRUE, FALSE, 0, 0, "", NONE };

/* whose multiplayer and campaign rules come with the next one asked for, besides
its owner's (a creator profile's player: tag_rebuild_rules_by) */
static char rules_by[24];

/* ---------- private code */

static void rebuild_release(
	void)
{
	if (rebuild.ticket)
		community_net_forget(rebuild.ticket);
	rebuild.ticket = 0;
	/* (the game's free refuses NULL: cseries.h's match_free) */
	if (rebuild.job)
	{
		short index;

		for (index = 0; index < rebuild.job->rules_count; index++)
		{
			if (rebuild.job->rules[index].text)
				free(rebuild.job->rules[index].text);
		}
		free(rebuild.job);
	}
	rebuild.job = NULL;
}

static void rebuild_fail(
	char const *why)
{
	snprintf(rebuild.message, sizeof(rebuild.message), "%s", why);
	error(_error_silent, "tag rebuild: %s", why);
	port_tag_profiles_downloaded_writes(0);
	tag_injector_extract_end();
	rebuild_release();
	rebuild.ended_at = system_milliseconds() | 1;
	rebuild.state = _tag_rebuild_failed;
}

static long rebuild_target(
	void)
{
	return rebuild.folder[0] ? port_tag_profiles_find(rebuild.folder) : NONE;
}

static void text_of(
	struct server_json_document const *document,
	int token,
	char const *key,
	char *text,
	int size)
{
	server_json_get_string(document, server_json_member(document, token, key), text, size);
}

/* a tag's map in the plan, made the first time */
static short plan_map(
	struct rebuild_job *job,
	short source,
	char const *name,
	char const *file,
	char const *version,
	char const *workshop)
{
	short index;

	for (index = 0; index < job->map_count; index++)
	{
		struct rebuild_map const *map = &job->maps[index];

		if (map->source == source && !_stricmp(map->name, name) && !strcmp(map->version, version) &&
			!strcmp(map->workshop, workshop))
			return index;
	}
	if (job->map_count == REBUILD_MAPS)
		return NONE;
	index = job->map_count++;
	csmemset(&job->maps[index], 0, sizeof(job->maps[index]));
	job->maps[index].source = source;
	/* (a map of no source known: looked for by its name as Custom
	Edition's, its tags' fingerprints telling whether they are the owner's) */
	job->maps[index].state = source == _map_source_none && !name[0] ? _map_unavailable : _map_looking;
	snprintf(job->maps[index].name, sizeof(job->maps[index].name), "%s", name);
	snprintf(job->maps[index].file, sizeof(job->maps[index].file), "%s", file);
	snprintf(job->maps[index].version, sizeof(job->maps[index].version), "%s", version);
	snprintf(job->maps[index].workshop, sizeof(job->maps[index].workshop), "%s", workshop);
	return index;
}

/* the instructions read into the job: FALSE when they are not */
static boolean instructions_read(
	struct rebuild_job *job)
{
	struct server_json_document document;
	int data, profile, list, authors;
	short index;
	double revision = 0;
	boolean read;

	if (!server_json_parse_tokens(&document, job->answer, (int)strlen(job->answer), 12, 65536))
		return FALSE;
	data = server_json_member(&document, 0, "data");
	profile = data >= 0 ? server_json_member(&document, data, "profile") : -1;
	list = profile >= 0 ? server_json_member(&document, profile, "tags") : -1;
	read = list >= 0;
	if (read)
	{
		text_of(&document, profile, "name", job->name, sizeof(job->name));
		text_of(&document, profile, "owner", job->owner, sizeof(job->owner));
		/* (its owner's and authors' names, kept to show them by) */
		{
			char owner_name[64] = "";
			int names = server_json_member(&document, profile, "authorNames");

			text_of(&document, profile, "ownerName", owner_name, sizeof(owner_name));
			tag_publish_name_learn(job->owner, owner_name);
			for (index = 0; names >= 0 && index < REBUILD_AUTHORS; index++)
			{
				int author = server_json_element(&document, server_json_member(&document, profile, "authors"), index);
				char id[24] = "";
				char name[64] = "";

				if (author < 0 || !server_json_get_string(&document, author, id, sizeof(id)))
					break;
				text_of(&document, names, id, name, sizeof(name));
				tag_publish_name_learn(id, name);
			}
		}
		server_json_get_number(&document, server_json_member(&document, profile, "revision"), &revision);
		job->revision = (long)revision;
		authors = server_json_member(&document, profile, "authors");
		for (index = 0; authors >= 0 && index < REBUILD_AUTHORS; index++)
		{
			int author = server_json_element(&document, authors, index);

			if (author < 0)
				break;
			server_json_get_string(&document, author, job->authors[job->author_count], sizeof(job->authors[0]));
			job->author_count++;
		}
		/* (its files, when its owner sent them all, of this revision) */
		{
			int files = server_json_member(&document, profile, "files");
			int token;
			int complete = 0;
			int current = 0;
			double count = 0.0;
			double files_revision = -1.0;

			token = files >= 0 ? server_json_member(&document, files, "complete") : -1;
			if (token >= 0)
				server_json_get_boolean(&document, token, &complete);
			token = files >= 0 ? server_json_member(&document, files, "current") : -1;
			if (token >= 0)
				server_json_get_boolean(&document, token, &current);
			token = files >= 0 ? server_json_member(&document, files, "bytes") : -1;
			if (token >= 0)
				server_json_get_number(&document, token, &job->files_bytes);
			token = files >= 0 ? server_json_member(&document, files, "count") : -1;
			if (token >= 0)
				server_json_get_number(&document, token, &count);
			token = files >= 0 ? server_json_member(&document, files, "revision") : -1;
			if (token >= 0)
				server_json_get_number(&document, token, &files_revision);
			job->files_count = (short)count;
			job->files_sent = files >= 0 && files_revision >= 0.0;
			job->files_revision = (long)files_revision;
			job->files_current = current != 0;
			job->files_complete = complete != 0;
			/* (chosen at the question: DOWNLOAD THE TAG PROFILE) */
			job->from_files = FALSE;
		}
		authors = server_json_member(&document, profile, "pictures");
		for (index = 0; authors >= 0 && index < PROFILE_PICTURES_CHOSEN; index++)
		{
			int picture = server_json_element(&document, authors, index);

			if (picture < 0)
				break;
			if (server_json_get_string(&document, picture, job->pictures[job->picture_count], PROFILE_PICTURE_HASH_SIZE) &&
				strlen(job->pictures[job->picture_count]) == PROFILE_PICTURE_HASH_LENGTH)
				job->picture_count++;
		}
		/* (the multiplayer and campaign rules that come with it) */
		authors = server_json_member(&document, profile, "rules");
		for (index = 0; authors >= 0 && index < REBUILD_RULES; index++)
		{
			int entry = server_json_element(&document, authors, index);
			struct rebuild_rules *rules = &job->rules[job->rules_count];
			char kind[16] = "";
			double number = 0;
			char *text;

			if (entry < 0)
				break;
			csmemset(rules, 0, sizeof(*rules));
			text_of(&document, entry, "id", rules->id, sizeof(rules->id));
			text_of(&document, entry, "kind", kind, sizeof(kind));
			text_of(&document, entry, "owner", rules->owner, sizeof(rules->owner));
			server_json_get_number(&document, server_json_member(&document, entry, "revision"), &number);
			rules->revision = (long)number;
			rules->campaign = !strcmp(kind, "campaign");
			text = malloc(REBUILD_RULES_TEXT + 1);
			if (!text || strlen(rules->id) != 32 || (!rules->campaign && strcmp(kind, "multiplayer")) ||
				!server_json_get_string(&document, server_json_member(&document, entry, "text"), text,
					REBUILD_RULES_TEXT + 1) || !text[0])
			{
				if (text)
					free(text);
				continue;
			}
			rules->text = text;
			job->rules_count++;
		}
	}
	for (index = 0; read && index < REBUILD_TAGS; index++)
	{
		int entry = server_json_element(&document, list, index);
		struct rebuild_tag *tag = &job->tags[job->tag_count];
		char group[8] = "";
		char source[16] = "";
		char file[128] = "";
		char version[12] = "";
		char workshop[24] = "";
		int settings, edits, enabled;
		short key;

		if (entry < 0)
			break;
		csmemset(tag, 0, sizeof(*tag));
		text_of(&document, entry, "group", group, sizeof(group));
		text_of(&document, entry, "path", tag->path, sizeof(tag->path));
		text_of(&document, entry, "map", tag->map, sizeof(tag->map));
		text_of(&document, entry, "source", source, sizeof(source));
		text_of(&document, entry, "mapFile", file, sizeof(file));
		text_of(&document, entry, "mapVersion", version, sizeof(version));
		text_of(&document, entry, "workshop", workshop, sizeof(workshop));
		text_of(&document, entry, "fingerprint", tag->fingerprint, sizeof(tag->fingerprint));
		if (!group[0] || !tag->path[0])
			continue;
		for (key = 0; key < 4; key++)
			tag->group = tag->group << 8 | (unsigned char)(group[key] ? group[key] : ' ');
		tag->enabled = !server_json_get_boolean(&document, server_json_member(&document, entry, "enabled"), &enabled) ||
			enabled;
		settings = server_json_member(&document, entry, "settings");
		for (key = 0; settings >= 0 && key < REBUILD_SETTINGS; key++)
			text_of(&document, settings, setting_keys[key], tag->settings[key], sizeof(tag->settings[0]));
		/* (its edits: a table of numbers, each key then its value) */
		edits = server_json_member(&document, entry, "edits");
		if (edits >= 0 && document.tokens[edits].type == _server_json_object)
		{
			int token = edits + 1;
			int member;

			for (member = 0; member < document.tokens[edits].size && job->edit_count < REBUILD_EDITS; member++)
			{
				struct rebuild_edit *edit = &job->edits[job->edit_count];

				if (token < 0 || token + 1 >= document.count)
					break;
				server_json_get_string(&document, token, edit->key, sizeof(edit->key));
				if (edit->key[0] && server_json_get_number(&document, token + 1, &edit->value))
				{
					edit->tag = job->tag_count;
					job->edit_count++;
				}
				token = server_json_skip(&document, token + 1);
			}
		}
		tag->stock = !strcmp(source, "stock");
		tag->map_index = tag->stock ? NONE :
			!strcmp(source, "custom") ? plan_map(job, _map_source_custom, tag->map, file, version, "") :
			!strcmp(source, "mcc") ? plan_map(job, _map_source_mcc, tag->map, file, "", workshop) :
			plan_map(job, _map_source_none, tag->map, file, version, workshop);
		job->tag_count++;
	}
	server_json_document_free(&document);
	return read && strlen(job->id) == 32;
}

/* an MCC map here: of its name, of its Workshop item when it names one (its
path the level's) */
static boolean mcc_map_find(
	struct rebuild_map *map)
{
	short count = mcc_maps_count(FALSE);
	short mcc;

	short pass;

	/* (first its item's; then one of the name in a package of no item known,
	copied in by hand: its tags' fingerprints tell whether it is the owner's) */
	for (pass = 0; pass < 2; pass++)
	{
		for (mcc = 0; mcc < count; mcc++)
		{
			char const *level_name = mcc_maps_level_name(mcc);
			char const *item = mcc_maps_item_id(mcc);

			if (!level_name || _stricmp(tag_name_strip_path(level_name), map->name))
				continue;
			if (pass ? map->workshop[0] && item[0] : map->workshop[0] && strcmp(item, map->workshop))
				continue;
			snprintf(map->path, sizeof(map->path), "%s", level_name);
			return TRUE;
		}
	}
	return FALSE;
}

/* the maps looked for: here, in the archive, or none. FALSE while the
archive's list is not read */
static boolean plan_maps(
	struct rebuild_job *job,
	unsigned long now)
{
	boolean settled = TRUE;
	short index;

	for (index = 0; index < job->map_count; index++)
	{
		struct rebuild_map *map = &job->maps[index];
		unsigned long version = strtoul(map->version, NULL, 16);

		if (map->state != _map_looking)
			continue;
		if (map->source == _map_source_mcc)
		{
			/* (not here: its Workshop item installed by Steam, on a build that
			can reach it; whether signed in is asked as it is started) */
			if (mcc_map_find(map))
				map->state = _map_here;
			else
				map->state = map->workshop[0] && steam_downloads_supported() ? _map_workshop : _map_workshop_missing;
			continue;
		}
		/* (a Custom Edition map: that version here, else the archive's) */
		if (map->version[0] ? custom_edition_map_find_version(map->name, version, map->path) :
			custom_edition_map_file_path(map->name, map->path))
		{
			map->state = _map_here;
			continue;
		}
		/* (no version known: the archive's one map of the name) */
		if (!map->version[0])
		{
			unsigned long found = 0;

			switch (map_archive_lookup_name(map->name, &found, &map->size))
			{
			case MAP_ARCHIVE_LOOKUP_FOUND:
				snprintf(map->version, sizeof(map->version), "%08lX", found);
				map->state = _map_archive;
				break;
			case MAP_ARCHIVE_LOOKUP_MISSING:
				map->state = _map_unavailable;
				break;
			default:
				if (now - rebuild.planning_since < REBUILD_ARCHIVE_WAIT_MILLISECONDS)
					settled = FALSE;
				else
					map->state = _map_unavailable;
				break;
			}
			continue;
		}
		map_archive_start();
		switch (map_archive_lookup(map->name, version, &map->size))
		{
		case MAP_ARCHIVE_LOOKUP_FOUND:
			map->state = _map_archive;
			break;
		case MAP_ARCHIVE_LOOKUP_MISSING:
			map->state = _map_unavailable;
			break;
		default:
			if (now - rebuild.planning_since < REBUILD_ARCHIVE_WAIT_MILLISECONDS)
				settled = FALSE;
			else
				map->state = _map_unavailable;
			break;
		}
	}
	return settled;
}

/* ---------- the work: each row's download, and each map's tags taken out

Two downloads at a time: the map archive's (its maps the lightest first) and
Steam's (its Workshop items the lightest first, their sizes asked of it),
MCC's shared files with them; and once every download is done, a map a
tick its tags taken out. A map not had (not downloaded, not opened) leaves its tags
out, and the rest goes on: the profile made without them (incomplete). */

/* whether a Workshop item is installed in mcc_maps (any map of it) */
static boolean workshop_item_here(
	char const *workshop)
{
	short count = mcc_maps_count(FALSE);
	short mcc;

	for (mcc = 0; workshop[0] && mcc < count; mcc++)
	{
		char const *item = mcc_maps_item_id(mcc);

		if (item && !strcmp(item, workshop))
			return TRUE;
	}
	return FALSE;
}

/* whether a Workshop item's row is done with: its maps' tags out (or not to be) */
static boolean workshop_unit_settled(
	unsigned long long id)
{
	short index;

	for (index = 0; index < rebuild.unit_count; index++)
	{
		struct rebuild_unit const *unit = &rebuild.units[index];

		if (unit->kind == _unit_workshop && strtoull(unit->workshop, NULL, 10) == id)
			return unit->state == _unit_done || unit->state == _unit_failed || unit->state == _unit_skipped;
	}
	return TRUE;
}

/* whether a download may start. The maps kept: both lanes at once. Deleted
after: one map at a time, each's tags taken out and the map deleted (a
Workshop item removed) before the next comes, so no more than the biggest
is ever here at once */
static boolean download_may_start(
	void)
{
	short index;

	if (rebuild.keep)
		return TRUE;
	if (rebuild.archive_unit != NONE || rebuild.steam_unit != NONE || rebuild.removal_count ||
		steam_downloads_remove_busy())
		return FALSE;
	for (index = 0; index < rebuild.unit_count; index++)
	{
		short state = rebuild.units[index].state;

		if (index != rebuild.shared_unit && (state == _unit_downloading || state == _unit_ready ||
			state == _unit_extracting))
			return FALSE;
	}
	return TRUE;
}

static void unit_fail(
	struct rebuild_job *job,
	struct rebuild_unit *unit,
	char const *why)
{
	short index;

	unit->state = _unit_failed;
	snprintf(unit->why, sizeof(unit->why), "%s", why);
	error(_error_silent, "tag rebuild: %s: %s", unit->title, why);
	/* (its maps not to be had: their tags left out) */
	for (index = 0; index < job->map_count; index++)
	{
		struct rebuild_map *map = &job->maps[index];

		if (map->unit == unit - rebuild.units && map->state != _map_done)
		{
			map->state = _map_unavailable;
			snprintf(map->why, sizeof(map->why), "%s", why);
		}
	}
}

/* the archive's: the lightest map waiting downloaded, then waited for */
static void archive_lane(
	struct rebuild_job *job)
{
	struct rebuild_unit *unit;
	struct rebuild_map *map;
	unsigned long long done = 0;
	unsigned long long total = 0;
	unsigned long rate = 0;
	char why[128] = "";
	short index;

	if (rebuild.archive_unit == NONE)
	{
		short best = NONE;
		char file[128];
		char other[256];
		char digits[12];
		short digit;

		if (!download_may_start())
			return;
		for (index = 0; index < rebuild.unit_count; index++)
		{
			unit = &rebuild.units[index];
			if (unit->kind == _unit_archive && unit->state == _unit_waiting &&
				(best == NONE || unit->size < rebuild.units[best].size))
				best = index;
		}
		if (best == NONE)
			return;
		unit = &rebuild.units[best];
		map = &job->maps[unit->map];
		/* (another version of the name here: this one beside it, named for
		its version's digits, lowercase, as map sharing names one) */
		snprintf(digits, sizeof(digits), "%s", map->version);
		for (digit = 0; digits[digit]; digit++)
		{
			if (digits[digit] >= 'A' && digits[digit] <= 'F')
				digits[digit] = (char)(digits[digit] - 'A' + 'a');
		}
		if (custom_edition_map_file_path(map->name, other))
			snprintf(file, sizeof(file), "%s_%s.map", map->name, digits);
		else
			snprintf(file, sizeof(file), "%s.map", map->name);
		if (!map_archive_fetch(map->name, strtoul(map->version, NULL, 16), file))
		{
			unit_fail(job, unit, "The map archive could not be asked for it.");
			return;
		}
		snprintf(map->fetched, sizeof(map->fetched), "%s", file);
		unit->state = _unit_downloading;
		unit->percent = 0;
		rebuild.archive_unit = best;
		return;
	}
	unit = &rebuild.units[rebuild.archive_unit];
	map = &job->maps[unit->map];
	switch (map_archive_fetch_status(&done, &total, &rate, NULL, why, sizeof(why)))
	{
	case MAP_ARCHIVE_FETCH_RUNNING:
		unit->percent = total ? (short)(done * 100 / total) : 0;
		if (total)
			unit->size = total;
		return;
	case MAP_ARCHIVE_FETCH_DONE:
		map_archive_fetch_end();
		custom_edition_maps_look_again();
		rebuild.archive_unit = NONE;
		unit->percent = 100;
		if (custom_edition_map_find_version(map->name, strtoul(map->version, NULL, 16), map->path))
		{
			/* (the file found the one downloaded: a map of that version that
			was here under another name is never deleted after) */
			char const *base = strrchr(map->path, '\\');
			char const *slash = strrchr(map->path, '/');

			if (slash && (!base || slash > base))
				base = slash;
			map->downloaded = !_stricmp(base ? base + 1 : map->path, map->fetched);
			map->state = _map_here;
			unit->state = _unit_ready;
		}
		else
			unit_fail(job, unit, "Downloaded, but custom_maps does not have it.");
		return;
	default:
		map_archive_fetch_end();
		rebuild.archive_unit = NONE;
		map->path[0] = 0;
		unit_fail(job, unit, why[0] ? why : "The map archive's download failed.");
		return;
	}
}

/* a Workshop item's size and title, asked of Steam (signed in): its answer */
static short workshop_info(
	struct rebuild_unit *unit)
{
	unsigned long long size = 0;
	char title[96];

	if (unit->info == 1 || unit->info == -1)
		return unit->info;
	unit->info = (short)steam_downloads_item_info(strtoull(unit->workshop, NULL, 10), &size, title, sizeof(title));
	if (unit->info == 1)
	{
		unit->size = size;
		if (title[0])
			snprintf(unit->title, sizeof(unit->title), "%s", title);
	}
	return unit->info;
}

/* Steam's: the lightest Workshop item waiting installed (its maps with
it), then waited for */
static void steam_lane(
	struct rebuild_job *job,
	unsigned long now)
{
	struct rebuild_unit *unit;
	unsigned long progress[3];
	short status;
	short index;
	short unit_index;

	if (rebuild.steam_unit == NONE)
	{
		short best = NONE;
		boolean asking = FALSE;

		for (index = 0; index < rebuild.unit_count; index++)
		{
			unit = &rebuild.units[index];
			if (unit->kind != _unit_workshop || unit->state != _unit_waiting)
				continue;
			switch (workshop_info(unit))
			{
			case 0:
				asking = TRUE;
				break;
			case -1:
				/* (signed in, Steam has none of it: not to be had) */
				if (steam_downloads_signed_in())
				{
					unit_fail(job, unit, "Steam has no Workshop item of that id, or no files of it.");
					continue;
				}
				break;
			}
			/* (one of size known before one not) */
			if (best == NONE || (unit->info == 1 && (rebuild.units[best].info != 1 ||
				unit->size < rebuild.units[best].size)))
				best = index;
		}
		if (best == NONE || (asking && now - rebuild.working_since < REBUILD_INFO_WAIT_MILLISECONDS) ||
			!download_may_start())
			return;
		unit = &rebuild.units[best];
		unit->existed = workshop_item_here(unit->workshop);
		if (!steam_downloads_install_start(strtoull(unit->workshop, NULL, 10)))
		{
			unit_fail(job, unit, "Not signed in to Steam: its maps come from the Steam Workshop.");
			return;
		}
		unit->state = _unit_downloading;
		unit->percent = 0;
		rebuild.steam_unit = best;
		return;
	}
	unit = &rebuild.units[rebuild.steam_unit];
	unit_index = rebuild.steam_unit;
	status = (short)steam_downloads_install_status();
	if (status == STEAM_INSTALL_UNDER_WAY)
	{
		steam_downloads_install_progress(progress);
		if (progress[1])
		{
			unit->percent = (short)((unsigned long long)progress[0] * 100 / progress[1]);
			unit->size = (unsigned long long)progress[1] * 1024;
		}
		return;
	}
	rebuild.steam_unit = NONE;
	if (status != STEAM_INSTALL_DONE)
	{
		char why[160];

		steam_downloads_install_why(why, sizeof(why));
		unit_fail(job, unit, why);
		return;
	}
	unit->percent = 100;
	mcc_maps_rescan();
	/* (each map of the item: here now, or not in it) */
	unit->state = _unit_failed;
	for (index = 0; index < job->map_count; index++)
	{
		struct rebuild_map *map = &job->maps[index];

		if (map->unit != unit_index)
			continue;
		map->downloaded = TRUE;
		if (mcc_map_find(map))
		{
			map->state = _map_here;
			unit->state = _unit_ready;
		}
		else
		{
			map->state = _map_unavailable;
			snprintf(map->why, sizeof(map->why), "Installed, but the item has no map of that name.");
			error(_error_silent, "tag rebuild: Workshop item %s installed, but %s is not in it", unit->workshop,
				map->name);
		}
	}
	if (unit->state == _unit_failed)
		snprintf(unit->why, sizeof(unit->why), "Installed, but none of its maps the profile names is in it.");
	/* (its item let go once its tags are out, unless the maps are kept or
	it was installed before) */
	if (!rebuild.keep && !unit->existed && rebuild.removal_count < REBUILD_REMOVALS)
		rebuild.removals[rebuild.removal_count++] = strtoull(unit->workshop, NULL, 10);
}

/* MCC's shared files (fetched with the first Workshop item): their row */
static void shared_lane(
	void)
{
	struct rebuild_unit *unit;

	if (rebuild.shared_unit == NONE)
		return;
	unit = &rebuild.units[rebuild.shared_unit];
	if (unit->state != _unit_downloading)
		return;
	switch (steam_downloads_shared_state())
	{
	case 1:
		return;
	case -1:
		unit->state = _unit_failed;
		snprintf(unit->why, sizeof(unit->why), "Steam did not give them: MCC maps' tags may not be taken out.");
		return;
	default:
		unit->state = _unit_done;
		unit->percent = 100;
		return;
	}
}

static void extract_map(struct rebuild_job *job, short map_index);

/* (every download done) a map here a tick, its tags taken out. Its row
done once all its maps are */
static void extract_step(
	struct rebuild_job *job)
{
	boolean shared_coming = rebuild.shared_unit != NONE &&
		rebuild.units[rebuild.shared_unit].state == _unit_downloading;
	short index;

	/* (not before every map is downloaded: the downloads first, then the
	tags taken out of them all) */
	for (index = 0; index < rebuild.unit_count; index++)
	{
		if ((rebuild.keep && rebuild.units[index].state == _unit_waiting) ||
			(rebuild.units[index].state == _unit_downloading && index != rebuild.shared_unit))
			return;
	}
	for (index = 0; index < job->map_count; index++)
	{
		struct rebuild_map *map = &job->maps[index];
		struct rebuild_unit *unit;
		short other;
		boolean left = FALSE;
		boolean made_any = FALSE;

		if (map->state != _map_here || map->unit == NONE)
			continue;
		unit = &rebuild.units[map->unit];
		if (unit->state != _unit_ready && unit->state != _unit_extracting)
			continue;
		if (map->source == _map_source_mcc && shared_coming)
			continue;
		unit->state = _unit_extracting;
		extract_map(job, index);
		for (other = 0; other < job->map_count; other++)
		{
			if (job->maps[other].unit != map->unit)
				continue;
			left = left || job->maps[other].state == _map_here;
			made_any = made_any || job->maps[other].state == _map_done;
		}
		if (left)
			return;
		if (made_any)
			unit->state = _unit_done;
		else
		{
			unit->state = _unit_failed;
			snprintf(unit->why, sizeof(unit->why), "%s", map->why[0] ? map->why : "Its tags could not be taken out.");
		}
		return;
	}
}

/* whether every row is done with (made, failed or left out) */
static boolean work_settled(
	void)
{
	short index;

	for (index = 0; index < rebuild.unit_count; index++)
	{
		short state = rebuild.units[index].state;

		if (state == _unit_waiting || state == _unit_downloading || state == _unit_ready || state == _unit_extracting)
			return FALSE;
	}
	return TRUE;
}

/* the profile made into: the downloaded one given, else a new one */
static boolean target_make(
	struct rebuild_job *job)
{
	long target;
	long tag;
	short index;

	if (rebuild.into_downloaded)
	{
		target = rebuild_target();
		if (target == NONE)
			return FALSE;
		/* (its tags the owner's has not, taken out: of a downloaded one only.
		The player's own keeps the tags they added since) */
		port_tag_profiles_downloaded_writes(1);
		for (tag = port_tag_profiles_downloaded(target) ? port_tag_profiles_tag_count(target) - 1 : -1; tag >= 0; tag--)
		{
			boolean kept = FALSE;

			for (index = 0; index < job->tag_count && !kept; index++)
			{
				kept = job->tags[index].group == port_tag_profiles_tag_group(target, tag) &&
					!_stricmp(job->tags[index].path, port_tag_profiles_tag_name(target, tag)) &&
					!strcmp(job->tags[index].map, port_tag_profiles_tag_map(target, tag));
			}
			if (!kept)
				port_tag_profiles_tag_remove(target, tag);
		}
		return TRUE;
	}
	target = port_tag_profiles_create(job->name[0] ? job->name : "Rebuilt profile");
	if (target == NONE)
		return FALSE;
	snprintf(rebuild.folder, sizeof(rebuild.folder), "%s", port_tag_profiles_folder(target));
	return TRUE;
}

/* a map's tags taken out of it */
static void extract_map(
	struct rebuild_job *job,
	short map_index)
{
	struct rebuild_map *map = &job->maps[map_index];
	short index;

	if (!tag_injector_extract_begin(map->path, map->source == _map_source_mcc, map->name))
	{
		error(_error_silent, "tag rebuild: %s cannot be opened", map->path);
		map->state = _map_unavailable;
		snprintf(map->why, sizeof(map->why), "The map could not be opened.");
		return;
	}
	for (index = 0; index < job->tag_count; index++)
	{
		struct rebuild_tag *tag = &job->tags[index];
		char reason[160];
		long target = rebuild_target();
		long made;
		char digits[40];

		if (tag->map_index != map_index || target == NONE)
			continue;
		if (!tag_injector_extract_tag(target, tag->group, tag->path, reason, sizeof(reason)))
		{
			error(_error_silent, "tag rebuild: %s of %s: %s", tag->path, map->name, reason);
			continue;
		}
		tag->made = TRUE;
		if (map->unit != NONE)
			rebuild.units[map->unit].made++;
		/* (the bundle the owner's was, by its fingerprint) */
		made = port_tag_profiles_tag_find_from(target, tag->group, tag->path, tag->map);
		if (tag->fingerprint[0] && made != NONE && port_tag_profiles_tag_fingerprint(target, made, digits, sizeof(digits)))
		{
			tag->checked = TRUE;
			tag->differs = strcmp(digits, tag->fingerprint) != 0;
			if (tag->differs)
				error(_error_silent, "tag rebuild: %s of %s is not the owner's (another bundle): kept", tag->path,
					map->name);
		}
	}
	tag_injector_extract_end();
	map->state = _map_done;
	/* (a map downloaded for this alone, let go once its tags are out: a
	Workshop item's whole, once all its maps' are, tag_rebuild_tick) */
	if (map->downloaded && !rebuild.keep && map->source != _map_source_mcc)
	{
		if (DeleteFileA(map->path))
			error(_error_silent, "tag rebuild: %s deleted, its tags taken out", map->path);
		custom_edition_maps_look_again();
	}
}

/* the settings and edits the owner's, the stock tags named, and the
profile's identity: the end */
static void finish(
	struct rebuild_job *job)
{
	long target = rebuild_target();
	char const *authors[REBUILD_AUTHORS];
	short index;
	short made = 0;
	short checked = 0;
	short differ = 0;
	int author;

	for (index = 0; target != NONE && index < job->tag_count; index++)
	{
		struct rebuild_tag *tag = &job->tags[index];
		long kept;
		short key;
		short edit;

		if (tag->stock && port_tag_profiles_tag_find_from(target, tag->group, tag->path, tag->map) == NONE)
			tag->made = port_tag_profiles_tag_add_stock(target, tag->group, tag->path) != NONE;
		else if (tag->stock)
			tag->made = TRUE;
		kept = tag->made ? port_tag_profiles_tag_find_from(target, tag->group, tag->path, tag->map) : NONE;
		/* (a stock tag of another number: by its path) */
		if (kept == NONE && tag->stock)
		{
			long count = port_tag_profiles_tag_count(target);

			for (kept = count - 1; kept >= 0; kept--)
			{
				if (port_tag_profiles_tag_is_stock(target, kept) && port_tag_profiles_tag_group(target, kept) == tag->group &&
					!_stricmp(port_tag_profiles_tag_name(target, kept), tag->path))
					break;
			}
		}
		if (kept == NONE || kept < 0)
			continue;
		made++;
		checked += tag->checked;
		differ += tag->differs;
		port_tag_profiles_tag_set_enabled(target, kept, tag->enabled);
		for (key = 0; key < REBUILD_SETTINGS; key++)
			port_tag_profiles_tag_set_option(target, kept, setting_keys[key], tag->settings[key]);
		port_tag_profiles_tag_clear_edits(target, kept, "");
		for (edit = 0; edit < job->edit_count; edit++)
		{
			if (job->edits[edit].tag == index)
				port_tag_profiles_tag_set_edit(target, kept, job->edits[edit].key, job->edits[edit].value);
		}
	}
	port_tag_profiles_downloaded_writes(0);
	/* (none of its tags made, into a profile new for it: none kept, and it
	failed) */
	if (!made && target != NONE && !rebuild.into_downloaded)
	{
		port_tag_profiles_delete(target);
		port_tag_profiles_scan();
		rebuild.folder[0] = 0;
		rebuild_fail("None of its tags could be made: none of its maps could be had.");
		return;
	}
	if (target != NONE)
	{
		for (author = 0; author < job->author_count; author++)
			authors[author] = job->authors[author];
		/* (the player's own, made again here: its tags' changes scanned
		first, so the revision they would add is not one more than the
		server's, sent over it; and published only when whole: a copy
		without some of its tags is never sent over the server's) */
		if (port_tag_profiles_owner_id()[0] && !strcmp(job->owner, port_tag_profiles_owner_id()))
		{
			port_tag_profiles_scan();
			target = rebuild_target();
			if (target != NONE)
				port_tag_profiles_identity_adopt(target, job->id, job->revision, made < job->tag_count ? "" : "public");
		}
		else
			port_tag_profiles_downloaded_identity(target, job->id, job->owner, authors, job->author_count, job->revision, 0,
				"");
	}
	port_tag_profiles_scan();
	rebuild.made = rebuild_target();
	/* (its published pictures, downloaded for it) */
	{
		char const *hashes[PROFILE_PICTURES_CHOSEN];
		short picture;

		for (picture = 0; picture < job->picture_count; picture++)
			hashes[picture] = job->pictures[picture];
		if (job->picture_count && port_tag_profiles_owner_id()[0] && strcmp(job->owner, port_tag_profiles_owner_id()))
			profile_pictures_server_set(job->id, hashes, job->picture_count);
		/* (the player's own: its pictures theirs again, not to be taken anew) */
		else if (job->picture_count && rebuild.made != NONE)
			profile_pictures_adopt(rebuild.made, hashes, job->picture_count);
	}
	/* (its multiplayer and campaign rules, profiles playing it: the player's
	own made theirs again, as published) */
	{
		short index;
		short rules_made = 0;

		for (index = 0; rebuild.made != NONE && index < job->rules_count; index++)
		{
			struct rebuild_rules const *rules = &job->rules[index];
			boolean own = port_tag_profiles_owner_id()[0] && !strcmp(rules->owner, port_tag_profiles_owner_id());
			long made_rules = port_tag_rules_import(rules->campaign, rules->text, port_tag_profiles_folder(rebuild.made),
				rules->id, rules->revision, own);

			if (made_rules == NONE)
			{
				error(_error_silent, "tag rebuild: the %s rules %s could not be made", rules->campaign ? "campaign" :
					"multiplayer", rules->id);
				continue;
			}
			if (own)
				tag_publish_rules_mark_sent(rules->campaign, made_rules);
			rules_made++;
		}
		rebuild.rules_made = rules_made;
	}
	rebuild.incomplete = made < job->tag_count;
	rebuild.made_count = made;
	rebuild.tag_total = job->tag_count;
	snprintf(rebuild.message, sizeof(rebuild.message), "Made %s: %d of its %d tags%s%s.", job->name, made,
		job->tag_count, checked ? (differ ? ", some not the owner's bundles (another build of the map)" :
		", each its owner's") : "", made < job->tag_count ? "; the rest's maps could not be had (incomplete)" : "");
	error(_error_silent, "tag rebuild: %s", rebuild.message);
	rebuild_release();
	rebuild.ended_at = system_milliseconds() | 1;
	rebuild.state = _tag_rebuild_done;
}

/* ---------- its files, downloaded from the community server

A profile its owner sent the files of (UPLOAD FILES: tag_files_upload.c),
whole and of its revision, is downloaded as they are: its folder as a
network game's share has it (profile.toml, each tag's .tagref, the pack
and its index). GET /tag-profiles/<id>/files lists them; each is read in
parts of FILES_PART_BYTES (deflated, base64: GET .../files/<name>?offset=
&length=), FILES_LANES files at once, written into the share folder
.shared/<FILES_SHARE_PREFIX + id>; once all are, it is copied into the
profiles as a network game's share is (port_tag_profiles_shared_import), a
downloaded profile it was before let go, and finish() gives it its owner's
identity, settings, pictures and rules. The popup (social_menu_upload_draw)
says how it goes; its B cancels it (tag_rebuild_cancel). */

#define FILES_PART_BYTES (2L * 1024L * 1024L)
#define FILES_ANSWER_BYTES (3L * 1024L * 1024L + 4096L)
#define FILES_LANES 3
#define FILES_MAXIMUM 600
#define FILES_ENDED_SHOWN 6000UL

extern long port_tag_profiles_downloaded_find(char const *id);
extern long port_tag_profiles_shared_import(char const *id);
extern int port_tag_profiles_shared_delete(char const *id);
extern int port_tag_profiles_shared_remove(char const *name);
extern int port_tag_profiles_shared_files_begin(char const *id);
extern int port_tag_profiles_shared_file_write(char const *id, char const *name, unsigned long offset,
	void const *bytes, unsigned long size);
extern int port_tag_store_inflate(void const *stored, unsigned long stored_size, void *destination, unsigned long size);

struct files_fetch_file
{
	char name[128];
	unsigned long size;
	unsigned long have;
};

static struct
{
	boolean active;
	char share[40];
	struct files_fetch_file *files;
	short file_count;
	short next;
	struct
	{
		short file;
		int ticket;
		char *answer;
	} lanes[FILES_LANES];
	double total;
	double done;
	unsigned long began;
	/* (how it ended, for the popup) */
	boolean failed;
	boolean dismissed;
} files_fetch;

static void files_fetch_release(
	boolean delete_share)
{
	short lane;

	for (lane = 0; lane < FILES_LANES; lane++)
	{
		if (files_fetch.lanes[lane].ticket)
			community_net_forget(files_fetch.lanes[lane].ticket);
		files_fetch.lanes[lane].ticket = 0;
		if (files_fetch.lanes[lane].answer)
			free(files_fetch.lanes[lane].answer);
		files_fetch.lanes[lane].answer = NULL;
	}
	if (files_fetch.files)
		free(files_fetch.files);
	files_fetch.files = NULL;
	if (delete_share && files_fetch.share[0])
		port_tag_profiles_shared_delete(files_fetch.share);
	files_fetch.active = FALSE;
}

static void files_fetch_fail(
	char const *why)
{
	files_fetch_release(TRUE);
	files_fetch.failed = TRUE;
	files_fetch.dismissed = FALSE;
	rebuild_fail(why);
	rebuild.ended_at = system_milliseconds() | 1;
}

/* a name in an address: its spaces and the like as %XX */
static void files_url_name(
	char const *name,
	char *encoded,
	size_t size)
{
	static char const digits[] = "0123456789ABCDEF";
	size_t length = 0;

	for (; *name && length + 4 < size; name++)
	{
		unsigned char character = (unsigned char)*name;

		if ((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
			(character >= '0' && character <= '9') || character == '-' || character == '_' || character == '.')
		{
			encoded[length++] = (char)character;
		}
		else
		{
			encoded[length++] = '%';
			encoded[length++] = digits[character >> 4];
			encoded[length++] = digits[character & 15];
		}
	}
	encoded[length] = 0;
}

static boolean files_fetch_begin(
	struct rebuild_job *job)
{
	char server[256];
	char url[384];

	files_fetch_release(FALSE);
	if (!community_net_address(server, sizeof(server)))
		return FALSE;
	/* (its share folder: "s" and the id's first 31 digits) */
	snprintf(files_fetch.share, sizeof(files_fetch.share), "s%.31s", job->id);
	snprintf(url, sizeof(url), "%s/tag-profiles/%s/files", server, job->id);
	rebuild.ticket = community_net_get(url, NULL, REBUILD_ANSWER_BYTES);
	if (!rebuild.ticket)
		return FALSE;
	files_fetch.active = TRUE;
	files_fetch.file_count = 0;
	files_fetch.next = 0;
	files_fetch.total = 0.0;
	files_fetch.done = 0.0;
	files_fetch.failed = FALSE;
	files_fetch.dismissed = FALSE;
	files_fetch.began = system_milliseconds();
	snprintf(rebuild.message, sizeof(rebuild.message), "Asking for its files...");
	return TRUE;
}

/* the list of its files taken: the share folder made, the lanes started */
static boolean files_list_read(
	struct rebuild_job *job)
{
	struct server_json_document document;
	int data, list;
	int index;

	if (!server_json_parse_tokens(&document, job->answer, (int)strlen(job->answer), 8, 65536))
		return FALSE;
	data = server_json_member(&document, 0, "data");
	list = data >= 0 ? server_json_member(&document, data, "files") : -1;
	/* (malloc, never calloc: the game's free takes only its own malloc's) */
	files_fetch.files = (struct files_fetch_file *)malloc(FILES_MAXIMUM * sizeof(*files_fetch.files));
	if (files_fetch.files)
		memset(files_fetch.files, 0, FILES_MAXIMUM * sizeof(*files_fetch.files));
	for (index = 0; list >= 0 && files_fetch.files && index <= FILES_MAXIMUM; index++) /* AE hook */
	{
		int element = server_json_element(&document, list, index);
		struct files_fetch_file *file;
		int token;
		int stored = 0;
		double size = 0.0;

		if (element < 0)
			break;
		if (index == FILES_MAXIMUM) { server_json_document_free(&document); return FALSE; } /* AE hook */
		file = &files_fetch.files[files_fetch.file_count];
		token = server_json_member(&document, element, "stored");
		if (token >= 0)
			server_json_get_boolean(&document, token, &stored);
		token = server_json_member(&document, element, "size");
		if (token >= 0)
			server_json_get_number(&document, token, &size);
		if (!ae_community_files_entry_ok(size, files_fetch.total + size)) { server_json_document_free(&document); return FALSE; } /* AE hook */
		token = server_json_member(&document, element, "name");
		if (!stored || token < 0 || !server_json_get_string(&document, token, file->name, sizeof(file->name)))
		{
			server_json_document_free(&document);
			return FALSE;
		}
		file->size = (unsigned long)size;
		files_fetch.total += size;
		files_fetch.file_count++;
	}
	server_json_document_free(&document);
	return files_fetch.file_count > 0 && port_tag_profiles_shared_files_begin(files_fetch.share);
}

/* a lane's next part asked for: the next file not taken when its own is
done (an empty one written at once); FALSE when it has nothing left */
static boolean files_lane_ask(
	struct rebuild_job *job,
	short lane)
{
	char server[256];
	char name[400];
	char url[768];
	struct files_fetch_file *file;

	files_fetch.lanes[lane].ticket = 0;
	for (;;)
	{
		short at = files_fetch.lanes[lane].file;

		if (at != NONE && files_fetch.files[at].have < files_fetch.files[at].size)
			break;
		if (files_fetch.next >= files_fetch.file_count)
		{
			files_fetch.lanes[lane].file = NONE;
			return FALSE;
		}
		at = files_fetch.next++;
		files_fetch.lanes[lane].file = at;
		if (!files_fetch.files[at].size && !port_tag_profiles_shared_file_write(files_fetch.share, files_fetch.files[at].name,
			0, "", 0))
		{
			files_fetch_fail("Could not write a file");
			return FALSE;
		}
	}
	file = &files_fetch.files[files_fetch.lanes[lane].file];
	if (!files_fetch.lanes[lane].answer)
		files_fetch.lanes[lane].answer = (char *)malloc(FILES_ANSWER_BYTES);
	if (!files_fetch.lanes[lane].answer || !community_net_address(server, sizeof(server)))
	{
		files_fetch_fail("Out of memory");
		return FALSE;
	}
	files_url_name(file->name, name, sizeof(name));
	snprintf(url, sizeof(url), "%s/tag-profiles/%s/files/%s?offset=%lu&length=%ld", server, job->id, name, file->have,
		FILES_PART_BYTES);
	files_fetch.lanes[lane].ticket = community_net_get(url, NULL, FILES_ANSWER_BYTES);
	if (!files_fetch.lanes[lane].ticket)
	{
		files_fetch_fail("Server not reached");
		return FALSE;
	}
	return TRUE;
}

/* a lane's part come: inflated and written; FALSE when it is no part */
static boolean files_lane_take(
	short lane)
{
	struct files_fetch_file *file = &files_fetch.files[files_fetch.lanes[lane].file];
	char *answer = files_fetch.lanes[lane].answer;
	char *data = strstr(answer, "\"data\":\"");
	char *end;
	unsigned char *packed;
	unsigned char *bytes;
	unsigned long want = file->size - file->have < (unsigned long)FILES_PART_BYTES ? file->size - file->have :
		(unsigned long)FILES_PART_BYTES;
	int packed_size;
	boolean taken;

	if (!data)
		return FALSE;
	data += 8;
	end = strchr(data, '"');
	if (!end)
		return FALSE;
	*end = 0;
	packed = (unsigned char *)malloc(strlen(data) / 4 * 3 + 4);
	bytes = (unsigned char *)malloc(want ? want : 1);
	packed_size = packed ? server_base64_decode(data, packed, (int)(strlen(data) / 4 * 3 + 4)) : -1;
	taken = packed && bytes && packed_size > 0 && port_tag_store_inflate(packed, (unsigned long)packed_size, bytes, want) &&
		port_tag_profiles_shared_file_write(files_fetch.share, file->name, file->have, bytes, want);
	if (packed)
		free(packed);
	if (bytes)
		free(bytes);
	if (taken)
	{
		file->have += want;
		files_fetch.done += (double)want;
	}
	return taken;
}

/* the files written: copied into the profiles, the one of before let go */
static void files_fetch_import(
	struct rebuild_job *job)
{
	long before;
	long copy;
	char marker[64];
	short index;

	files_fetch_release(FALSE);
	port_tag_profiles_scan();
	before = port_tag_profiles_downloaded_find(job->id);
	if (before != NONE)
		port_tag_profiles_delete(before);
	copy = port_tag_profiles_shared_import(files_fetch.share);
	/* (the share folder and its marker let go: the copy is the profile) */
	port_tag_profiles_shared_delete(files_fetch.share);
	snprintf(marker, sizeof(marker), "%s.imported", files_fetch.share);
	port_tag_profiles_shared_remove(marker);
	if (copy == NONE || copy < 0)
	{
		files_fetch_fail("Could not make the profile");
		return;
	}
	snprintf(rebuild.folder, sizeof(rebuild.folder), "%s", port_tag_profiles_folder(copy));
	rebuild.into_downloaded = TRUE;
	/* (each of its tags the files hold: made; finish() gives them their
	settings and the profile its owner's identity) */
	port_tag_profiles_downloaded_writes(1);
	for (index = 0; index < job->tag_count; index++)
		job->tags[index].made = !job->tags[index].stock;
	finish(job);
}

static void files_fetch_tick(
	struct rebuild_job *job,
	unsigned long now)
{
	short lane;
	boolean working = FALSE;

	(void)now;
	/* (its list asked for) */
	if (!files_fetch.files)
	{
		int status = 0;
		int result;

		if (!rebuild.ticket)
			return;
		result = community_net_poll(rebuild.ticket, &status, job->answer, REBUILD_ANSWER_BYTES);
		if (result == _community_net_waiting)
			return;
		rebuild.ticket = 0;
		if (result != _community_net_answered || status != 200 || !files_list_read(job))
		{
			files_fetch_fail("Could not list its files");
			return;
		}
		for (lane = 0; lane < FILES_LANES; lane++)
			files_fetch.lanes[lane].file = NONE;
		for (lane = 0; lane < FILES_LANES && files_fetch.active; lane++)
			files_lane_ask(job, lane);
	}
	for (lane = 0; lane < FILES_LANES && files_fetch.active; lane++)
	{
		int status = 0;
		int result;

		if (!files_fetch.lanes[lane].ticket)
			continue;
		result = community_net_poll(files_fetch.lanes[lane].ticket, &status, files_fetch.lanes[lane].answer,
			FILES_ANSWER_BYTES);
		if (result == _community_net_waiting)
		{
			working = TRUE;
			continue;
		}
		files_fetch.lanes[lane].ticket = 0;
		if (result != _community_net_answered || status != 200 || !files_lane_take(lane))
		{
			files_fetch_fail("Download stopped: try again");
			return;
		}
		working |= files_lane_ask(job, lane);
	}
	if (!files_fetch.active)
		return;
	for (lane = 0; lane < FILES_LANES; lane++)
		working |= files_fetch.lanes[lane].ticket != 0;
	if (!working)
		files_fetch_import(job);
}

short tag_rebuild_files_status(
	char *name,
	long name_size,
	char *line,
	long line_size,
	real *done)
{
	unsigned long now = system_milliseconds();

	*done = 0.0f;
	snprintf(name, (size_t)name_size, "%s", rebuild.title);
	if (rebuild.state == _tag_rebuild_downloading && rebuild.job && rebuild.job->from_files)
	{
		unsigned long seconds = (now - files_fetch.began) / 1000;

		if (!files_fetch.files)
		{
			*done = -1.0f;
			snprintf(line, (size_t)line_size, "Asking the server");
		}
		else
		{
			*done = files_fetch.total > 0.0 ? (real)(files_fetch.done / files_fetch.total) : 0.0f;
			snprintf(line, (size_t)line_size, "%.0f of %.0f MB, %.0f KB/s", files_fetch.done / 1048576.0,
				files_fetch.total / 1048576.0 + 0.5, seconds ? files_fetch.done / 1024.0 / (double)seconds : 0.0);
		}
		return _tag_rebuild_files_working;
	}
	/* (how it ended, a while, of a download of files alone) */
	if ((rebuild.state != _tag_rebuild_done && rebuild.state != _tag_rebuild_failed) || !files_fetch.share[0] ||
		files_fetch.dismissed || !rebuild.ended_at || now - rebuild.ended_at > FILES_ENDED_SHOWN)
	{
		return _tag_rebuild_files_none;
	}
	/* (its end in a few words: the rest in the Tag Injector's own lines) */
	if (rebuild.state == _tag_rebuild_done)
		snprintf(line, (size_t)line_size, rebuild.incomplete ? "Downloaded, %d of %d tags" : "Downloaded",
			rebuild.made_count, rebuild.tag_total);
	else
		snprintf(line, (size_t)line_size, "%s", rebuild.message);
	*done = rebuild.state == _tag_rebuild_done ? 1.0f : 0.0f;
	return rebuild.state == _tag_rebuild_done ? _tag_rebuild_files_done : _tag_rebuild_files_failed;
}

void tag_rebuild_files_dismiss(
	void)
{
	files_fetch.dismissed = TRUE;
	files_fetch.share[0] = 0;
}

/* ---------- public code */

boolean tag_rebuild_start(
	char const *id,
	long into)
{
	char server[256];
	char url[384];

	if (rebuild.state != _tag_rebuild_idle && rebuild.state != _tag_rebuild_done && rebuild.state != _tag_rebuild_failed)
		return FALSE;
	rebuild_release();
	if (!id || strlen(id) != 32 || !community_net_address(server, sizeof(server)))
		return FALSE;
	rebuild.job = malloc(sizeof(*rebuild.job));
	if (!rebuild.job)
		return FALSE;
	csmemset(rebuild.job, 0, sizeof(*rebuild.job));
	snprintf(rebuild.job->id, sizeof(rebuild.job->id), "%s", id);
	(void)server; /* (the community server asked, with the community services' consent: community_net_send) */
	snprintf(url, sizeof(url), "/tag-profiles/%s%s%s", id, rules_by[0] ? "?rulesBy=" : "", rules_by);
	rules_by[0] = 0;
	rebuild.ticket = community_net_send(url, NULL, NULL);
	if (!rebuild.ticket)
	{
		rebuild_release();
		return FALSE;
	}
	rebuild.into_downloaded = into != NONE;
	rebuild.use_files = FALSE;
	snprintf(rebuild.folder, sizeof(rebuild.folder), "%s", into != NONE ? port_tag_profiles_folder(into) : "");
	rebuild.cursor = 0;
	rebuild.made = NONE;
	rebuild.unit_count = 0;
	rebuild.archive_unit = NONE;
	rebuild.steam_unit = NONE;
	rebuild.shared_unit = NONE;
	rebuild.shown = FALSE;
	rebuild.incomplete = FALSE;
	rebuild.ended_at = 0;
	snprintf(rebuild.message, sizeof(rebuild.message), "Reading its instructions...");
	rebuild.state = _tag_rebuild_fetching;
	return TRUE;
}

void tag_rebuild_cancel(
	void)
{
	/* (its files from the server: stopped, what came let go) */
	if (rebuild.state == _tag_rebuild_downloading && rebuild.job && rebuild.job->from_files)
	{
		files_fetch_release(TRUE);
		snprintf(rebuild.message, sizeof(rebuild.message), "Cancelled");
		rebuild_release();
		rebuild.ended_at = system_milliseconds() | 1;
		files_fetch.failed = TRUE;
		rebuild.state = _tag_rebuild_failed;
		return;
	}
	/* (once begun, it goes on to its end: its checklist up, nothing else
	taken) */
	if (rebuild.state == _tag_rebuild_downloading || rebuild.state == _tag_rebuild_extracting)
		return;
	rebuild_release();
	rebuild.state = _tag_rebuild_idle;
}

/* (confirmed) the checklist's rows: the maps here, then those the archive
downloads and Steam's Workshop items (each the lightest first), MCC's
shared files, and the maps not to be had */
static void units_build(
	struct rebuild_job *job)
{
	static short const order[] = { _map_here, _map_archive, _map_workshop };
	short pass;
	short index;

	rebuild.unit_count = 0;
	rebuild.archive_unit = NONE;
	rebuild.steam_unit = NONE;
	rebuild.shared_unit = NONE;
	for (index = 0; index < job->map_count; index++)
		job->maps[index].unit = NONE;
	for (pass = 0; pass <= (short)NUMBEROF(order); pass++)
	{
		for (index = 0; index < job->map_count; index++)
		{
			struct rebuild_map *map = &job->maps[index];
			struct rebuild_unit *unit = NULL;
			short tag;
			short at;

			if (map->unit != NONE)
				continue;
			if (pass < (short)NUMBEROF(order) ? map->state != order[pass] :
				map->state != _map_unavailable && map->state != _map_workshop_missing)
				continue;
			/* (a Workshop item's maps: one row) */
			if (map->state == _map_workshop)
			{
				for (at = 0; at < rebuild.unit_count && !unit; at++)
				{
					if (rebuild.units[at].kind == _unit_workshop && !strcmp(rebuild.units[at].workshop, map->workshop))
						unit = &rebuild.units[at];
				}
			}
			if (!unit)
			{
				if (rebuild.unit_count == REBUILD_UNITS)
					continue;
				unit = &rebuild.units[rebuild.unit_count++];
				csmemset(unit, 0, sizeof(*unit));
				unit->map = index;
				unit->percent = NONE;
				snprintf(unit->title, sizeof(unit->title), "%s", map->name);
				switch (map->state)
				{
				case _map_here:
					unit->kind = _unit_here;
					unit->state = _unit_ready;
					snprintf(unit->detail, sizeof(unit->detail), "%s", map->source == _map_source_mcc ?
						"Already in mcc_maps" : "Already in custom_maps");
					break;
				case _map_archive:
					unit->kind = _unit_archive;
					unit->size = map->size;
					snprintf(unit->detail, sizeof(unit->detail), "From the map archive");
					break;
				case _map_workshop:
					unit->kind = _unit_workshop;
					snprintf(unit->workshop, sizeof(unit->workshop), "%s", map->workshop);
					if (map->item_title[0])
						snprintf(unit->title, sizeof(unit->title), "%s", map->item_title);
					else
						snprintf(unit->title, sizeof(unit->title), "Workshop item %s", map->workshop);
					snprintf(unit->detail, sizeof(unit->detail), "From the Steam Workshop: %s", map->name);
					break;
				default:
					unit->kind = _unit_missing;
					unit->state = _unit_skipped;
					snprintf(unit->detail, sizeof(unit->detail), "%s", map->source == _map_source_mcc ?
						(map->workshop[0] ? "This build can't reach Steam" : "No Steam Workshop item is known for it") :
						map->version[0] || map->name[0] ? "Not in the map archive" : "Its map is not known");
					break;
				}
			}
			else
			{
				size_t length = strlen(unit->detail);

				snprintf(unit->detail + length, sizeof(unit->detail) - length, ", %s", map->name);
			}
			map->unit = (short)(unit - rebuild.units);
			for (tag = 0; tag < job->tag_count; tag++)
				unit->tags += job->tags[tag].map_index == index;
		}
	}
	/* (MCC's shared files, with the first Workshop item, when missing) */
	for (index = 0; index < rebuild.unit_count; index++)
	{
		if (rebuild.units[index].kind != _unit_workshop)
			continue;
		if (steam_downloads_shared_fetch() == 1 && rebuild.unit_count < REBUILD_UNITS)
		{
			struct rebuild_unit *unit = &rebuild.units[rebuild.unit_count];

			csmemset(unit, 0, sizeof(*unit));
			unit->kind = _unit_shared;
			unit->state = _unit_downloading;
			unit->map = NONE;
			unit->percent = NONE;
			snprintf(unit->title, sizeof(unit->title), "MCC's shared files");
			snprintf(unit->detail, sizeof(unit->detail), "From Steam: the bitmaps and sounds MCC maps read");
			rebuild.shared_unit = rebuild.unit_count++;
		}
		break;
	}
}

boolean tag_rebuild_confirm(
	void)
{
	if (rebuild.state != _tag_rebuild_planned || !rebuild.job)
		return FALSE;
	/* (its files, from the community server, when that answer was taken and
	they are whole and of its revision: no maps, no checklist; the popup
	says how it goes, social_menu_upload_draw) */
	rebuild.job->from_files = rebuild.use_files && tag_rebuild_files_ready();
	if (rebuild.use_files && !rebuild.job->from_files)
	{
		snprintf(rebuild.message, sizeof(rebuild.message), "Its uploaded files are out of date: recreate it from its maps.");
		return FALSE;
	}
	if (rebuild.job->from_files)
	{
		if (!files_fetch_begin(rebuild.job))
		{
			snprintf(rebuild.message, sizeof(rebuild.message), "Its files cannot be asked for now: try again.");
			return FALSE;
		}
		snprintf(rebuild.title, sizeof(rebuild.title), "%s", rebuild.job->name[0] ? rebuild.job->name : "Tag profile");
		rebuild.working_since = system_milliseconds();
		rebuild.ended_at = 0;
		rebuild.shown = FALSE;
		rebuild.state = _tag_rebuild_downloading;
		tag_publish_downloaded(rebuild.job->id, "rebuild");
		return TRUE;
	}
	/* (its MCC maps' Workshop items need a Steam sign-in) */
	if (tag_rebuild_steam_needed() && !steam_downloads_signed_in())
	{
		snprintf(rebuild.message, sizeof(rebuild.message), "Its MCC maps come from the Steam Workshop: sign in to Steam "
			"(MODS > MCC MAPS > STEAM WORKSHOP), or it cannot be downloaded.");
		return FALSE;
	}
	/* (room for the maps: all of them kept, or the biggest deleted after) */
	{
		unsigned long long bytes = 0;
		boolean known = TRUE;

		if (!tag_rebuild_answer_size(rebuild.keep, &bytes, &known, NULL))
		{
			snprintf(rebuild.message, sizeof(rebuild.message), "Not enough space on this device for its maps.");
			return FALSE;
		}
	}
	units_build(rebuild.job);
	snprintf(rebuild.title, sizeof(rebuild.title), "%s", rebuild.job->name[0] ? rebuild.job->name : "Tag profile");
	/* (the profile made first: each map's tags go in as it comes) */
	if (!target_make(rebuild.job))
	{
		rebuild_fail("The profile cannot be made (the log says why).");
		return FALSE;
	}
	rebuild.cursor = 0;
	rebuild.working_since = system_milliseconds();
	rebuild.ended_at = 0;
	rebuild.shown = TRUE;
	rebuild.state = _tag_rebuild_downloading;
	/* (a download tried: counted on its owner's creator profile) */
	tag_publish_downloaded(rebuild.job->id, "rebuild");
	return TRUE;
}

short tag_rebuild_state(
	void)
{
	return rebuild.state;
}

boolean tag_rebuild_keep_maps(
	void)
{
	return rebuild.keep;
}

void tag_rebuild_keep_maps_toggle(
	void)
{
	rebuild.keep = !rebuild.keep;
}

long tag_rebuild_made(
	void)
{
	return rebuild.made;
}

void tag_rebuild_status(
	char *text,
	short size)
{
	snprintf(text, size, "%s", rebuild.message);
}

void tag_rebuild_details(
	char *text,
	short size)
{
	struct rebuild_job const *job = rebuild.job;
	size_t length = 0;
	short index;

	text[0] = 0;
	if (!job || rebuild.state < _tag_rebuild_planned)
	{
		snprintf(text, size, "%s", rebuild.message);
		return;
	}
	length += (size_t)snprintf(text + length, size - length, "%s by %s, revision %ld: %d tags from %d maps.\n \n",
		job->name, tag_publish_name_of(job->owner), job->revision, job->tag_count, job->map_count);
	/* (its uploaded files out of date: said; made from its maps here) */
	if (job->files_sent && tag_rebuild_files_offer(NULL, NULL) == _tag_rebuild_files_offer_outdated &&
		length < (size_t)size)
	{
		length += (size_t)snprintf(text + length, size - length, "Its uploaded files are of revision %ld: out of "
			"date.\n \n", job->files_revision);
	}
	for (index = 0; index < job->map_count && length < (size_t)size; index++)
	{
		struct rebuild_map const *map = &job->maps[index];
		char const *state = map->state == _map_here ? "here" : map->state == _map_archive ? "from the map archive" :
			map->state == _map_workshop_missing ? "its Workshop item cannot be installed here" :
			map->state == _map_workshop ? "from the Steam Workshop (signed in)" :
			map->state == _map_done ? "done" : map->state == _map_looking ? "..." : "not to be had";

		if (map->state == _map_archive)
			length += (size_t)snprintf(text + length, size - length, "%s: %s (%.1f MB)\n", map->name, state,
				(double)map->size / (1024.0 * 1024.0));
		else
			length += (size_t)snprintf(text + length, size - length, "%s: %s\n", map->name, state);
	}
}

void tag_rebuild_tick(
	void)
{
	struct rebuild_job *job = rebuild.job;
	unsigned long now = system_milliseconds();

	/* (the Workshop items installed for one made, its maps not kept: removed
	once it is no longer at work) */
	if (rebuild.removal_count && workshop_unit_settled(rebuild.removals[0]) &&
		steam_downloads_remove_item(rebuild.removals[0]))
	{
		error(_error_silent, "tag rebuild: Workshop item %llu removed, its tags taken out", rebuild.removals[0]);
		rebuild.removal_count--;
		memmove(&rebuild.removals[0], &rebuild.removals[1], rebuild.removal_count * sizeof(rebuild.removals[0]));
	}
	switch (rebuild.state)
	{
	case _tag_rebuild_fetching:
	{
		int status = 0;
		int result = community_net_poll(rebuild.ticket, &status, job->answer, REBUILD_ANSWER_BYTES);

		if (result == _community_net_waiting)
			return;
		rebuild.ticket = 0;
		if (result != _community_net_answered || status != 200)
		{
			rebuild_fail(status == 404 ? "No such profile is published (or it is its owner's alone)." :
				"The community server did not answer.");
			return;
		}
		if (!instructions_read(job))
		{
			rebuild_fail("The profile's instructions could not be read.");
			return;
		}
		/* (its maps planned even when its owner uploaded its files: the
		question offers both, recreated from its maps or its files
		downloaded) */
		rebuild.planning_since = now;
		snprintf(rebuild.message, sizeof(rebuild.message), "Looking for its maps...");
		rebuild.state = _tag_rebuild_planning;
		return;
	}
	case _tag_rebuild_planning:
		if (!plan_maps(job, now))
			return;
		{
			short missing = 0;
			short index;

			for (index = 0; index < job->map_count; index++)
				missing += job->maps[index].state == _map_unavailable || job->maps[index].state == _map_workshop_missing;
			snprintf(rebuild.message, sizeof(rebuild.message), "%d maps: %d not to be had.",
				job->map_count, missing);
		}
		rebuild.state = _tag_rebuild_planned;
		return;
	case _tag_rebuild_planned:
		/* (its Workshop items' titles and sizes, signed in: the question
		names them) */
		{
			short index;

			for (index = 0; steam_downloads_signed_in() && index < job->map_count; index++)
			{
				struct rebuild_map *map = &job->maps[index];
				unsigned long long size = 0;
				char title[96];

				if (map->state == _map_workshop && !map->item_title[0] &&
					steam_downloads_item_info(strtoull(map->workshop, NULL, 10), &size, title, sizeof(title)) == 1)
				{
					snprintf(map->item_title, sizeof(map->item_title), "%s", title[0] ? title : map->workshop);
					map->size = size;
				}
			}
		}
		return;
	case _tag_rebuild_downloading:
	case _tag_rebuild_extracting:
		/* (its files, from the community server) */
		if (job->from_files)
		{
			files_fetch_tick(job, now);
			return;
		}
		archive_lane(job);
		steam_lane(job, now);
		shared_lane();
		extract_step(job);
		if (rebuild.state == _tag_rebuild_downloading && rebuild.archive_unit == NONE && rebuild.steam_unit == NONE &&
			work_settled())
			finish(job);
		return;
	default:
		return;
	}
}

/* ---------- the plan read (a creator profile's DETAILS) */

char const *tag_rebuild_id(
	void)
{
	return rebuild.job && rebuild.state != _tag_rebuild_idle ? rebuild.job->id : "";
}

boolean tag_rebuild_profile(
	char const **name,
	char const **owner,
	long *revision)
{
	struct rebuild_job const *job = rebuild.job;

	if (!job || rebuild.state < _tag_rebuild_planning)
		return FALSE;
	*name = job->name;
	*owner = job->owner;
	*revision = job->revision;
	return TRUE;
}

short tag_rebuild_tag_count(
	void)
{
	return rebuild.job && rebuild.state >= _tag_rebuild_planning ? rebuild.job->tag_count : 0;
}

unsigned long tag_rebuild_tag_group(
	short tag)
{
	return tag >= 0 && tag < tag_rebuild_tag_count() ? rebuild.job->tags[tag].group : 0;
}

boolean tag_rebuild_tag_stock(
	short tag)
{
	return tag >= 0 && tag < tag_rebuild_tag_count() && rebuild.job->tags[tag].stock;
}

static boolean map_of_kind(
	struct rebuild_map const *map,
	short kind)
{
	/* (a map of no source known: with Custom Edition's, as not to be had) */
	return kind == _tag_rebuild_maps_mcc ? map->source == _map_source_mcc :
		kind == _tag_rebuild_maps_custom && map->source != _map_source_mcc;
}

short tag_rebuild_map_count(
	short kind)
{
	struct rebuild_job const *job = rebuild.job;
	short count = 0;
	short index;

	if (!job || rebuild.state < _tag_rebuild_planning)
		return 0;
	/* (the stock game's: one, its tags' maps named as the profile has them) */
	if (kind == _tag_rebuild_maps_stock)
	{
		for (index = 0; index < job->tag_count; index++)
		{
			if (job->tags[index].stock)
				return 1;
		}
		return 0;
	}
	for (index = 0; index < job->map_count; index++)
		count += map_of_kind(&job->maps[index], kind);
	return count;
}

boolean tag_rebuild_map(
	short kind,
	short index,
	char const **name,
	short *where)
{
	struct rebuild_job const *job = rebuild.job;
	short at;

	if (!job || rebuild.state < _tag_rebuild_planning || index < 0)
		return FALSE;
	if (kind == _tag_rebuild_maps_stock)
	{
		if (index || !tag_rebuild_map_count(kind))
			return FALSE;
		*name = "Stock game";
		*where = _tag_rebuild_map_here;
		return TRUE;
	}
	for (at = 0; at < job->map_count; at++)
	{
		struct rebuild_map const *map = &job->maps[at];

		if (!map_of_kind(map, kind) || index-- != 0)
			continue;
		*name = map->name;
		switch (map->state)
		{
		case _map_looking: *where = _tag_rebuild_map_looking; break;
		case _map_here:
		case _map_done: *where = _tag_rebuild_map_here; break;
		case _map_archive: *where = _tag_rebuild_map_archive; break;
		case _map_workshop: *where = _tag_rebuild_map_steam; break;
		case _map_workshop_missing: *where = _tag_rebuild_map_workshop; break;
		default:
			/* (one whose download failed; an MCC map's Workshop item not to be
			had; a Custom Edition map this build cannot download: the
			browser's) */
			if (map->why[0])
				*where = _tag_rebuild_map_failed;
			else if (map->source == _map_source_mcc)
				*where = _tag_rebuild_map_workshop;
			else
				*where = !map_archive_available() ? _tag_rebuild_map_no_archive : _tag_rebuild_map_missing;
			break;
		}
		return TRUE;
	}
	return FALSE;
}

short tag_rebuild_map_tags(
	short kind,
	short index)
{
	struct rebuild_job const *job = rebuild.job;
	short count = 0;
	short at;
	short tag;

	if (!job || rebuild.state < _tag_rebuild_planning || index < 0)
		return 0;
	if (kind == _tag_rebuild_maps_stock)
	{
		for (tag = 0; !index && tag < job->tag_count; tag++)
			count += job->tags[tag].stock;
		return count;
	}
	for (at = 0; at < job->map_count; at++)
	{
		if (!map_of_kind(&job->maps[at], kind) || index-- != 0)
			continue;
		for (tag = 0; tag < job->tag_count; tag++)
			count += !job->tags[tag].stock && job->tags[tag].map_index == at;
		return count;
	}
	return 0;
}

boolean tag_rebuild_steam_needed(
	void)
{
	short index;

	for (index = 0; rebuild.job && rebuild.state >= _tag_rebuild_planning && index < rebuild.job->map_count; index++)
	{
		if (rebuild.job->maps[index].state == _map_workshop)
			return TRUE;
	}
	return FALSE;
}

void tag_rebuild_missing(
	short *archive,
	unsigned long long *archive_bytes,
	short *steam,
	short *missing)
{
	struct rebuild_job const *job = rebuild.job;
	short index;

	*archive = 0;
	*archive_bytes = 0;
	*steam = 0;
	*missing = 0;
	for (index = 0; job && rebuild.state >= _tag_rebuild_planning && index < job->map_count; index++)
	{
		struct rebuild_map const *map = &job->maps[index];

		if (map->state == _map_archive)
		{
			(*archive)++;
			*archive_bytes += map->size;
		}
		else if (map->state == _map_workshop)
			(*steam)++;
		else if (map->state == _map_unavailable || map->state == _map_workshop_missing)
			(*missing)++;
	}
}

short tag_rebuild_makeable(
	void)
{
	struct rebuild_job const *job = rebuild.job;
	short count = 0;
	short index;

	for (index = 0; job && rebuild.state >= _tag_rebuild_planning && index < job->tag_count; index++)
	{
		struct rebuild_tag const *tag = &job->tags[index];
		short state = tag->map_index != NONE ? job->maps[tag->map_index].state : _map_unavailable;

		count += tag->stock || state == _map_here || state == _map_archive || state == _map_done ||
			state == _map_workshop;
	}
	return count;
}

static void size_text(char *text, size_t size, unsigned long long bytes);

/* the space free where downloads go: NONE (all ones) when it is not known */
static unsigned long long disk_free(
	char const *folder)
{
	ULARGE_INTEGER available;
	ULARGE_INTEGER total;
	ULARGE_INTEGER free_total;

	if (!GetDiskFreeSpaceExA(folder, &available, &total, &free_total) &&
		!GetDiskFreeSpaceExA("d:\\", &available, &total, &free_total))
		return ~0ULL;
	return available.QuadPart;
}

/* what is to be downloaded: the map archive's maps and the Workshop items
(each once), their sizes in all and the biggest of each; whether every
Workshop item's size is known yet */
static void plan_downloads(
	short *archive,
	unsigned long long *archive_bytes,
	unsigned long long *archive_biggest,
	short *items,
	unsigned long long *item_bytes,
	unsigned long long *item_biggest,
	boolean *sizes_known)
{
	struct rebuild_job const *job = rebuild.job;
	short index;

	*archive = 0;
	*items = 0;
	*archive_bytes = *archive_biggest = *item_bytes = *item_biggest = 0;
	*sizes_known = TRUE;
	for (index = 0; job && index < job->map_count; index++)
	{
		struct rebuild_map const *map = &job->maps[index];
		short other;
		boolean first = TRUE;

		if (map->state == _map_archive)
		{
			(*archive)++;
			*archive_bytes += map->size;
			*archive_biggest = MAX(*archive_biggest, map->size);
			continue;
		}
		if (map->state != _map_workshop)
			continue;
		/* (an item's maps: the item once) */
		for (other = 0; other < index && first; other++)
			first = job->maps[other].state != _map_workshop || strcmp(job->maps[other].workshop, map->workshop);
		if (!first)
			continue;
		(*items)++;
		if (map->item_title[0] && map->size)
		{
			*item_bytes += map->size;
			*item_biggest = MAX(*item_biggest, map->size);
		}
		else
			*sizes_known = FALSE;
	}
}

enum
{
	/* (room left over, past what is downloaded) */
	REBUILD_SPACE_MARGIN = 32 * 1024 * 1024,
};

boolean tag_rebuild_answer_size(
	boolean keep,
	unsigned long long *bytes,
	boolean *sizes_known,
	unsigned long long *free_bytes)
{
	short archive;
	short items;
	unsigned long long archive_bytes;
	unsigned long long archive_biggest;
	unsigned long long item_bytes;
	unsigned long long item_biggest;
	unsigned long long custom_free;
	unsigned long long mcc_free;
	boolean fits;

	plan_downloads(&archive, &archive_bytes, &archive_biggest, &items, &item_bytes, &item_biggest, sizes_known);
	custom_free = archive ? disk_free(CUSTOM_EDITION_MAP_DIRECTORY) : ~0ULL;
	mcc_free = items ? disk_free(MCC_MAPS_DIRECTORY) : ~0ULL;
	if (keep)
	{
		/* (every map here at once: on one disk, all of them on it) */
		*bytes = archive_bytes + item_bytes;
		if (archive && items && custom_free == mcc_free)
			fits = custom_free == ~0ULL || *bytes + REBUILD_SPACE_MARGIN <= custom_free;
		else
			fits = (custom_free == ~0ULL || archive_bytes + REBUILD_SPACE_MARGIN <= custom_free) &&
				(mcc_free == ~0ULL || item_bytes + REBUILD_SPACE_MARGIN <= mcc_free);
	}
	else
	{
		/* (one at a time, each deleted before the next: the biggest) */
		*bytes = MAX(archive_biggest, item_biggest);
		fits = (custom_free == ~0ULL || archive_biggest + REBUILD_SPACE_MARGIN <= custom_free) &&
			(mcc_free == ~0ULL || item_biggest + REBUILD_SPACE_MARGIN <= mcc_free);
	}
	if (free_bytes)
		*free_bytes = MIN(custom_free, mcc_free);
	return fits;
}

/* ---------- its uploaded files (its owner's UPLOAD FILES) */

short tag_rebuild_files_offer(
	long *revision,
	double *bytes)
{
	struct rebuild_job const *job = rebuild.job;

	if (revision)
		*revision = job ? job->files_revision : 0;
	if (bytes)
		*bytes = job ? job->files_bytes : 0.0;
	if (!job || rebuild.state < _tag_rebuild_planning || !job->files_sent)
		return _tag_rebuild_files_offer_none;
	/* (of an older revision than the one published: the owner has not sent
	its newest; or sent but not all of them stored yet) */
	if (!job->files_current || job->files_revision != job->revision)
		return _tag_rebuild_files_offer_outdated;
	if (!job->files_complete)
		return _tag_rebuild_files_offer_incomplete;
	return _tag_rebuild_files_offer_ready;
}

boolean tag_rebuild_files_ready(
	void)
{
	return tag_rebuild_files_offer(NULL, NULL) == _tag_rebuild_files_offer_ready;
}

void tag_rebuild_use_files_set(
	boolean use)
{
	rebuild.use_files = use;
}

/* the question's paragraph about its uploaded files ("" when it has none) */
static size_t question_files_text(
	char *text,
	size_t size)
{
	long revision = 0;
	double bytes = 0.0;
	char amount[24];

	switch (tag_rebuild_files_offer(&revision, &bytes))
	{
	case _tag_rebuild_files_offer_ready:
		size_text(amount, sizeof(amount), (unsigned long long)bytes);
		return (size_t)snprintf(text, size, "\rIts owner uploaded its files (%s): DOWNLOAD THE TAG PROFILE takes them "
			"as they are, no maps needed.\r", amount);
	case _tag_rebuild_files_offer_outdated:
		return (size_t)snprintf(text, size, "\rIts uploaded files are of revision %ld, out of date (it is at revision "
			"%ld): it can only be recreated from its maps.\r", revision, rebuild.job->revision);
	case _tag_rebuild_files_offer_incomplete:
		return (size_t)snprintf(text, size, "\rIts uploaded files are not all on the server yet: it can only be "
			"recreated from its maps.\r");
	}
	text[0] = 0;
	return 0;
}

/* ---------- the question DOWNLOAD asks (social_menu.c's modal) */

short tag_rebuild_question(
	char *text,
	short size)
{
	struct rebuild_job const *job = rebuild.job;
	short archive = 0;
	short items = 0;
	short missing = 0;
	short missing_tags = 0;
	short makeable = tag_rebuild_makeable();
	unsigned long long archive_bytes = 0;
	unsigned long long archive_biggest = 0;
	unsigned long long item_bytes = 0;
	unsigned long long item_biggest = 0;
	unsigned long long keep_bytes = 0;
	unsigned long long delete_bytes = 0;
	unsigned long long free_bytes = 0;
	boolean sizes_known = TRUE;
	boolean keep_fits;
	boolean delete_fits;
	char amount[24];
	size_t length = 0;
	short index;
	short tag;

	text[0] = 0;
	if (!job || rebuild.state != _tag_rebuild_planned)
		return _tag_rebuild_ask_none;
	plan_downloads(&archive, &archive_bytes, &archive_biggest, &items, &item_bytes, &item_biggest, &sizes_known);
	for (index = 0; index < job->map_count; index++)
	{
		if (job->maps[index].state != _map_unavailable && job->maps[index].state != _map_workshop_missing)
			continue;
		missing++;
		for (tag = 0; tag < job->tag_count; tag++)
			missing_tags += job->tags[tag].map_index == index;
	}
	length += (size_t)snprintf(text + length, size - length, "%s, revision %ld, by %s: %d tags from %d maps.\r\r",
		job->name, job->revision, tag_publish_name_of(job->owner), job->tag_count, job->map_count);
	if (items && !steam_downloads_signed_in())
	{
		length += (size_t)snprintf(text + length, size - length, "%d Steam Workshop item%s needed: sign in to Steam to "
			"download %s.\r\rWithout a Steam sign-in this tag profile can't be recreated from its maps.\r", items,
			items == 1 ? " is" : "s are", items == 1 ? "it" : "them");
		if (length < (size_t)size)
			question_files_text(text + length, size - length);
		return _tag_rebuild_ask_sign_in;
	}
	if (!archive && !items)
		length += (size_t)snprintf(text + length, size - length, "Every map it needs is here: nothing is downloaded.\r");
	else
	{
		length += (size_t)snprintf(text + length, size - length, "To download:\r");
		if (archive && length < (size_t)size)
		{
			size_text(amount, sizeof(amount), archive_bytes);
			length += (size_t)snprintf(text + length, size - length, "- %d map%s from the map archive (%s)\r",
				archive, archive == 1 ? "" : "s", amount);
		}
		if (items && length < (size_t)size)
		{
			size_text(amount, sizeof(amount), item_bytes);
			if (sizes_known)
				length += (size_t)snprintf(text + length, size - length, "- %d Steam Workshop item%s (%s)\r", items,
					items == 1 ? "" : "s", amount);
			else
				length += (size_t)snprintf(text + length, size - length, "- %d Steam Workshop item%s (asking Steam "
					"for their size...)\r", items, items == 1 ? "" : "s");
		}
	}
	if (missing && length < (size_t)size)
		length += (size_t)snprintf(text + length, size - length, "%d map%s can't be had: %d tag%s left out.\r",
			missing, missing == 1 ? "" : "s", missing_tags, missing_tags == 1 ? " is" : "s are");
	if (makeable < job->tag_count && length < (size_t)size)
		length += (size_t)snprintf(text + length, size - length, "%d of its %d tags can be made: it will be incomplete.\r",
			makeable, job->tag_count);
	if (length < (size_t)size)
		length += question_files_text(text + length, size - length);
	if (!archive && !items)
		return _tag_rebuild_ask_start;
	keep_fits = tag_rebuild_answer_size(TRUE, &keep_bytes, &sizes_known, &free_bytes);
	delete_fits = tag_rebuild_answer_size(FALSE, &delete_bytes, &sizes_known, NULL);
	if ((!keep_fits || !delete_fits) && free_bytes != ~0ULL && length < (size_t)size)
	{
		size_text(amount, sizeof(amount), free_bytes);
		length += (size_t)snprintf(text + length, size - length, delete_fits ? "Only %s free: not enough to keep them "
			"all.\r" : "Only %s free: not enough room for its biggest map. Free some space first.\r", amount);
	}
	if (length < (size_t)size)
		snprintf(text + length, size - length, tag_rebuild_files_ready() ? "\rRecreate it from its maps (keep them, or "
			"delete them after tag extraction is complete), or download its files?" :
			"\rKeep the source maps, or delete them after tag extraction is complete?");
	return _tag_rebuild_ask_keep;
}

void tag_rebuild_keep_maps_set(
	boolean keep)
{
	rebuild.keep = keep;
}

/* ---------- the checklist (interface.c, over everything, as the tag packs')

A panel in the middle of the screen while the profile is made: its title,
then a row a map or Workshop item: its name and where it comes from at the
left, and at the right whether it waits, how far its download is (a bar
under the row), its tags being taken out, done, failed (why, under it) or
not to be had. Nothing is taken until it is done; then kept up a while */

boolean tag_rebuild_checklist_shown(
	void)
{
	unsigned long now = system_milliseconds();

	if (!rebuild.shown)
		return FALSE;
	if (rebuild.state == _tag_rebuild_downloading || rebuild.state == _tag_rebuild_extracting)
		return TRUE;
	if ((rebuild.state == _tag_rebuild_done || rebuild.state == _tag_rebuild_failed) && rebuild.ended_at &&
		now - rebuild.ended_at < (unsigned long)(rebuild.state == _tag_rebuild_done && !rebuild.incomplete ?
			REBUILD_SHOWN_DONE_MILLISECONDS : REBUILD_SHOWN_PARTIAL_MILLISECONDS))
		return TRUE;
	rebuild.shown = FALSE;
	return FALSE;
}

static void checklist_wide(
	char const *text,
	wchar_t *wide,
	short size)
{
	short index;

	for (index = 0; text[index] && index < size - 1; index++)
		wide[index] = (wchar_t)(unsigned char)text[index];
	wide[index] = 0;
}

/* a text's width on the screen, in the font at the scale */
static short checklist_width(
	long font_index,
	real scale,
	char const *text)
{
	real_argb_color white;
	rectangle2d measure;
	rectangle2d text_bounds;
	rectangle2d cursor_bounds;
	wchar_t wide[200];

	checklist_wide(text, wide, (short)NUMBEROF(wide));
	if (!wide[0])
		return 0;
	measure.x0 = 0;
	measure.y0 = 0;
	measure.x1 = SHORT_MAX;
	measure.y1 = SHORT_MAX;
	white.alpha = white.red = white.green = white.blue = 1.0f;
	draw_string_set_draw_mode(font_index, NONE, 0, 0, &white);
	draw_unicode_string_compute_bounds(&measure, wide, &text_bounds, &cursor_bounds);
	return (short)(MAX(cursor_bounds.x0, text_bounds.x1) * scale + 0.5f);
}

/* a text cut to fit a width, "..." at its end when it was */
static void checklist_fit(
	long font_index,
	real scale,
	char const *text,
	short width,
	char *fitted,
	size_t size)
{
	size_t length;

	snprintf(fitted, size, "%s", text);
	if (checklist_width(font_index, scale, fitted) <= width)
		return;
	for (length = strlen(text); length > 0; length--)
	{
		size_t kept = length;

		/* (no space left before the dots) */
		while (kept > 1 && text[kept - 1] == ' ')
			kept--;
		snprintf(fitted, size, "%.*s...", (int)kept, text);
		if (checklist_width(font_index, scale, fitted) <= width)
			return;
	}
	snprintf(fitted, size, "...");
}

/* a text drawn in its box: at its left, or (justification 2) its right
edge at the box's (measured: the text's scale moves a right-justified
text's edge, so it is drawn from its left) */
static void checklist_text(
	long font_index,
	real scale,
	rectangle2d const *bounds,
	real_argb_color const *color,
	short justification,
	char const *text)
{
	rectangle2d scaled = *bounds;
	wchar_t wide[200];

	if (justification == 2)
	{
		scaled.x0 = (short)MAX(bounds->x0, bounds->x1 - checklist_width(font_index, scale, text));
		justification = 0;
	}
	checklist_wide(text, wide, (short)NUMBEROF(wide));
	/* (the text's scale shrinks its clip rectangle too: widened to the box's) */
	scaled.x1 = (short)(scaled.x0 + (bounds->x1 - scaled.x0) / scale + 0.5f);
	rasterizer_text_set_scale(scale, (real)scaled.x0, (real)scaled.y0);
	draw_string_set_draw_mode(font_index, NONE, justification, 0, color);
	rasterizer_draw_unicode_string(&scaled, NULL, NULL, 0, wide);
	rasterizer_text_set_scale(1.0f, 0.0f, 0.0f);
}

static void checklist_color(
	real_argb_color *color,
	real red,
	real green,
	real blue)
{
	color->alpha = 1.0f;
	color->red = red;
	color->green = green;
	color->blue = blue;
}

/* a size, in MB or GB */
static void size_text(
	char *text,
	size_t size,
	unsigned long long bytes)
{
	if (bytes >= 1024ULL * 1024ULL * 1024ULL)
		snprintf(text, size, "%.1f GB", (double)bytes / (1024.0 * 1024.0 * 1024.0));
	else
		snprintf(text, size, "%.1f MB", (double)bytes / (1024.0 * 1024.0));
}

void tag_rebuild_draw(
	void)
{
	long font_index;
	struct font_header *font;
	real scale;
	short line;
	short screen_width;
	short screen_height;
	short width;
	short height;
	short row_height;
	short padding;
	short rows_fit;
	short first = 0;
	short shown;
	short order[REBUILD_UNITS];
	short order_count;
	rectangle2d panel;
	rectangle2d bounds;
	real_argb_color white;
	real_argb_color grey;
	real_argb_color blue;
	real_argb_color red;
	real_argb_color gold;
	char text[200];
	char fitted[200];
	boolean working = rebuild.state == _tag_rebuild_downloading || rebuild.state == _tag_rebuild_extracting;
	short header_lines;
	short index;

	if (!tag_rebuild_checklist_shown())
		return;
	font_index = tag_loaded(FONT_GROUP_TAG, "ui\\small_ui");
	if (font_index == NONE)
		font_index = interface_get_tag_index(_interface_font_terminal);
	if (font_index == NONE)
		return;
	screen_width = (short)(render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0);
	screen_height = (short)(render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0);
	if (screen_width <= 0 || screen_height <= 0)
		return;
	font = font_definition_get(font_index);
	scale = (real)screen_height / 480.0f;
	line = (short)((font->ascending_height + font->descending_height + font->leading_height) * scale + 0.5f);
	if (line <= 0)
		return;
	padding = (short)(line / 2 + 1);
	row_height = (short)(line * 2 + padding);
	/* (as many rows as fit in nine tenths of the screen; more: the first
	of the order, and how many more) */
	rows_fit = (short)((screen_height * 9 / 10 - padding * 4 - line * 3) / row_height);
	rows_fit = (short)MAX(rows_fit, 1);
	/* the rows' order: those downloading, then those waiting to, then those
	downloaded (their tags being taken out, to be, or out), then those that
	failed or are not to be had */
	{
		short rank;

		order_count = 0;
		for (rank = 0; rank < 6; rank++)
		{
			for (index = 0; index < rebuild.unit_count && order_count < REBUILD_UNITS; index++)
			{
				short state = rebuild.units[index].state;
				short its = state == _unit_downloading ? 0 : state == _unit_waiting ? 1 :
					state == _unit_extracting ? 2 : state == _unit_ready ? 3 : state == _unit_done ? 4 : 5;

				if (its == rank)
					order[order_count++] = index;
			}
		}
	}
	shown = (short)MIN(order_count - first, order_count > rows_fit ? rows_fit - 1 : rows_fit);
	width = (short)(screen_width * 6 / 10);
	/* (at work: one line, what it does; done: two, how it went) */
	header_lines = working ? 1 : 2;
	height = (short)(padding * 3 + line * header_lines + row_height * shown + (rebuild.unit_count > rows_fit ? line : 0));
	panel.x0 = (short)((screen_width - width) / 2);
	panel.x1 = (short)(panel.x0 + width);
	panel.y0 = (short)((screen_height - height) / 2);
	panel.y1 = (short)(panel.y0 + height);
	draw_quad(&panel, 0xE0000000UL);
	checklist_color(&white, 1.0f, 1.0f, 1.0f);
	checklist_color(&grey, 0.65f, 0.65f, 0.65f);
	checklist_color(&blue, 0.16f, 0.59f, 1.0f);
	checklist_color(&red, 0.9f, 0.3f, 0.28f);
	checklist_color(&gold, 1.0f, 0.84f, 0.35f);
	bounds.x0 = (short)(panel.x0 + padding * 2);
	bounds.x1 = (short)(panel.x1 - padding * 2);
	bounds.y0 = (short)(panel.y0 + padding);
	bounds.y1 = (short)(bounds.y0 + line);
	if (working)
	{
		boolean downloading = FALSE;
		short made = 0;
		short total = 0;

		/* (the maps downloaded first, then their tags taken out; deleted
		after: a map at a time, each's tags out before the next comes) */
		for (index = 0; index < rebuild.unit_count; index++)
		{
			struct rebuild_unit const *unit = &rebuild.units[index];

			downloading = downloading || (index != rebuild.shared_unit && unit->state == _unit_downloading) ||
				(rebuild.keep && unit->state == _unit_waiting);
			made += unit->made;
			if (unit->kind != _unit_missing && unit->kind != _unit_shared && unit->state != _unit_failed)
				total += unit->tags;
			else if (unit->state == _unit_failed)
				total += unit->made;
		}
		if (downloading)
			snprintf(text, sizeof(text), "Downloading missing maps...");
		else if (rebuild.keep)
			snprintf(text, sizeof(text), "Maps downloaded. Extracting %d/%d tags.", made, total);
		else
			snprintf(text, sizeof(text), "Extracting %d/%d tags...", made, total);
	}
	else if (rebuild.state == _tag_rebuild_failed)
		snprintf(text, sizeof(text), "%s could not be downloaded.", rebuild.title);
	else if (rebuild.incomplete)
		snprintf(text, sizeof(text), "%s is downloaded, incomplete.", rebuild.title);
	else
		snprintf(text, sizeof(text), "%s is downloaded.", rebuild.title);
	checklist_fit(font_index, scale, text, (short)(bounds.x1 - bounds.x0), fitted, sizeof(fitted));
	checklist_text(font_index, scale, &bounds, rebuild.state == _tag_rebuild_failed ? &red :
		rebuild.incomplete && !working ? &gold : &white, 0, fitted);
	if (!working)
	{
		bounds.y0 = bounds.y1;
		bounds.y1 = (short)(bounds.y0 + line);
		if (rebuild.state == _tag_rebuild_failed)
			snprintf(text, sizeof(text), "%s", rebuild.message);
		else if (rebuild.incomplete)
			snprintf(text, sizeof(text), "%d of its %d tags made: the rest's maps could not be had.", rebuild.made_count,
				rebuild.tag_total);
		else if (rebuild.rules_made)
			snprintf(text, sizeof(text), "All of its %d tags made, and %d multiplayer or campaign profile%s with it.",
				rebuild.tag_total, rebuild.rules_made, rebuild.rules_made == 1 ? "" : "s");
		else
			snprintf(text, sizeof(text), "All of its %d tags made: TAG INJECTOR's DOWNLOADED PROFILES has it.",
				rebuild.tag_total);
		checklist_fit(font_index, scale, text, (short)(bounds.x1 - bounds.x0), fitted, sizeof(fitted));
		checklist_text(font_index, scale, &bounds, &grey, 0, fitted);
	}
	bounds.y0 = (short)(bounds.y1 + padding);
	for (index = first; index < first + shown; index++)
	{
		struct rebuild_unit const *unit = &rebuild.units[order[index]];
		char status[48];
		char detail[200];
		char size[24] = "";
		short percent = NONE;
		rectangle2d row;
		rectangle2d bar;
		boolean bad = unit->state == _unit_failed || unit->state == _unit_skipped;

		if (unit->size)
			size_text(size, sizeof(size), unit->size);
		switch (unit->state)
		{
		case _unit_waiting:
			snprintf(status, sizeof(status), "WAITING");
			break;
		case _unit_downloading:
			if (unit->percent != NONE && unit->kind != _unit_shared)
			{
				snprintf(status, sizeof(status), "%d%%", unit->percent);
				percent = unit->percent;
			}
			else
				snprintf(status, sizeof(status), "DOWNLOADING");
			break;
		case _unit_ready:
			snprintf(status, sizeof(status), "DOWNLOADED");
			percent = 100;
			break;
		case _unit_extracting:
			snprintf(status, sizeof(status), "TAKING TAGS OUT");
			percent = 100;
			break;
		case _unit_done:
			if (unit->kind == _unit_shared)
				snprintf(status, sizeof(status), "DONE");
			else
				snprintf(status, sizeof(status), "DONE: %d TAG%s", unit->made, unit->made == 1 ? "" : "S");
			percent = 100;
			break;
		case _unit_failed:
			snprintf(status, sizeof(status), "FAILED");
			percent = 100;
			break;
		default:
			snprintf(status, sizeof(status), "NOT TO BE HAD");
			break;
		}
		if (unit->state == _unit_failed)
			snprintf(detail, sizeof(detail), "%s", unit->why);
		else if (bad)
			snprintf(detail, sizeof(detail), "%s: its %d tag%s left out", unit->detail, unit->tags,
				unit->tags == 1 ? "" : "s");
		else if (size[0])
			snprintf(detail, sizeof(detail), "%s (%s)", unit->detail, size);
		else
			snprintf(detail, sizeof(detail), "%s", unit->detail);
		row = bounds;
		row.y1 = (short)(row.y0 + line);
		/* (its name cut short of its status, at the right) */
		checklist_fit(font_index, scale, unit->title, (short)(row.x1 - row.x0 - checklist_width(font_index, scale,
			status) - padding * 2), fitted, sizeof(fitted));
		checklist_text(font_index, scale, &row, bad ? &red : &white, 0, fitted);
		checklist_text(font_index, scale, &row, unit->state == _unit_done ? &blue : bad ? &red : &grey, 2 /* right */,
			status);
		row.y0 = row.y1;
		row.y1 = (short)(row.y0 + line);
		checklist_fit(font_index, scale, detail, (short)(row.x1 - row.x0), fitted, sizeof(fitted));
		checklist_text(font_index, scale, &row, unit->state == _unit_failed ? &red : &grey, 0, fitted);
		/* (the bar, under the row) */
		bar.x0 = bounds.x0;
		bar.x1 = bounds.x1;
		bar.y0 = (short)(row.y1 + padding / 4);
		bar.y1 = (short)(bar.y0 + MAX(padding / 3, 2));
		draw_quad(&bar, 0x40FFFFFFUL);
		if (percent != NONE)
		{
			bar.x1 = (short)(bar.x0 + (long)(bounds.x1 - bounds.x0) * PIN(percent, 0, 100) / 100);
			draw_quad(&bar, unit->state == _unit_failed ? 0xE0E04C47UL : 0xE02896FFUL);
		}
		bounds.y0 = (short)(bounds.y0 + row_height);
	}
	if (order_count > rows_fit)
	{
		bounds.y1 = (short)(bounds.y0 + line);
		snprintf(text, sizeof(text), "%d of %d shown", shown, order_count);
		checklist_text(font_index, scale, &bounds, &grey, 0, text);
	}
}

void tag_rebuild_rules_by(
	char const *code)
{
	snprintf(rules_by, sizeof(rules_by), "%s", code ? code : "");
	/* (a code or public id: letters, digits and dashes alone, in the URL) */
	{
		short index;

		for (index = 0; rules_by[index]; index++)
		{
			char c = rules_by[index];

			if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-'))
			{
				rules_by[0] = 0;
				break;
			}
		}
	}
}

short tag_rebuild_rules_count(
	void)
{
	return rebuild.job && rebuild.state >= _tag_rebuild_planning ? rebuild.job->rules_count : 0;
}
