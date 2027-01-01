/*
PORT_TAG_PROFILES.C

The tag injector's profiles (port_tag_profiles.h): the folders of the data
root's tag_injector folder, each a profile, which holds a profile.toml and
the tag bundles of its tags (port/linux/game/tag_bundle.h), one a file:

	tag_injector/
	  Brutes/
	    profile.toml
	    carbine.weap.tagbundle
	    brute major carbine.actv.tagbundle

	name = "Brutes"
	format = 1

	[[tags]]
	map = "firefight-fissurefall"
	group = "weap"
	tag = "cmt\\weapons\\covenant\\carbine\\carbine"
	file = "carbine.weap.tagbundle"
	enabled = true
	faction = "covenant"
	class = "automatic"
	custom_type = "Carbine"
	hud = "auto"
	replace = true
	name = "Brute Carbine"
	pickup = "text"
	pickup_text = "Brute Carbine"

A tag's enabled, and its settings (port_tag_profiles.h's
port_tag_profiles_tag_option), may be left out: it is on, and its settings
"" (the randomizer finds them by its tag's name). A build before them reads
the profile as it did, without them. A tag's name is the one the menus show
it by, which the player gave it; its path (tag) stays its map's, which its
bundle has and a level knows it by.

A tag is its group, path and map together: two maps' tags of one path (two
maps' needlers, weapons\needler\needler) are two tags of the profile, each
of its own, and a level that has a tag of that path, or plays both, adds
each beside it as "path#map" (port/linux/game/tag_injector.c), which
port_tag_profiles_tag_find finds it by. A tag with "replace" on (a boolean,
"replace = true") is not added beside the level's: the level's tag of its
path is the tag's own instead (tag_injector.c), and its own tags of the paths
it names are added as its map had them.

A stock tag (stock = true, file "") is one of the campaign's own, which the
profile names but does not hold (the campaign maps are the player's own,
and their tags no one's to give): its settings and its edits alone, as its
map "stock" (or "stock 2", "stock 3"... for each more of the same path, a
tag of its own). A level copies it from the campaign map that has it and
plays the copy, beside the original, with those edits; a build before them
leaves it out.

A tag added is kept as port_tag_store.c keeps it: its tags in a tag file
(carbine.weap.tagref), and its pixels, samples and vertices in the
profile's pack (tags.pack, tags.index), each once whichever tags have them,
compressed. A bundle as it was taken out (carbine.weap.tagbundle, as an
earlier build kept them, or ce_tags extract writes) is read as it is; the
Tag Injector's menu stores those as it opens (tag_injector_profile_store).
A profile with a tag file is of format 2, which an earlier build does not
list.

A profile holds its bundles, rather than naming the maps they come from:
it is played without those maps, and can be given to another machine
whole. The Tag Injector menu (Settings > Gameplay, menu_functions.c) makes
profiles and takes tags out of maps into them (tag_injector.c), and the
randomizer's Go Crazy adds the tags of the profile game.tag_injection_profile
names to a level.

A folder without profile.toml is not a profile, and a profile made for a
later format than this build's is not listed. A tag whose bundle is missing
is listed, and left out where it is played.

A network game's shared profile (port/linux/game/tag_multiplayer.c) is a
folder of tag_injector/.shared, named for the hash of its archive: the
host's weapons a multiplayer game plays (or the tags a co-op game plays),
made from one of its profiles, and a client's download of it. It is no scan's (the menus never list it): it is
opened alone, into a slot of its own past the profiles found, and kept
there whatever scans come. Its archive (<id>.tagshare beside it) is its
folder's files in one, as map sharing sends one file:

	"OCETAGS1", a count (little-endian, 4 bytes), and of each file its
	name's length (4 bytes), its name and its size (4 bytes); then each
	file's bytes, in that order

whose names are those of a profile's folder alone (no folder, nor one
beginning with a dot).
*/

#include "platform.h"
#include "port_config.h"
#include "port_tag_meta.h"
#include "port_tag_mp_profiles.h"
#include "port_tag_profiles.h"
#include "port_tag_store.h"
#include "posix.h"
#include "tomlc17.h"
#include "monocypher.h"

#include <SDL3/SDL.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---------- constants */

/* the profiles' format this build reads, and writes: 2 has tag files (a
profile of bundles alone is written 1, which an earlier build reads) */
#define TAG_PROFILES_FORMAT 2
#define TAG_PROFILES_BUNDLES_FORMAT 1

#define MAXIMUM_TAG_PROFILES 64
#define MAXIMUM_PROFILE_TAGS 256
#define MAXIMUM_FOLDER_LENGTH 64
#define MAXIMUM_NAME_LENGTH 64
#define MAXIMUM_TAG_NAME_LENGTH 256
#define MAXIMUM_MAP_NAME_LENGTH 64
#define MAXIMUM_FILE_NAME_LENGTH 128
#define MAXIMUM_PATH_LENGTH 1024
#define MAXIMUM_OPTION_LENGTH 32
/* a tag's edits (port_tag_profiles_tag_edit_*): the most a tag has, and the
longest key */
#define MAXIMUM_TAG_EDITS 512
#define MAXIMUM_EDIT_KEY_LENGTH 48
/* the most a character takes in profile.toml (\u00XX) */
#define TOML_CHARACTER_LENGTH 6
/* the most bundles open at once (a level's: tag_injector.c's
MAXIMUM_INJECTED_BUNDLES, and a few more), and what their reads go
through on their way into the Xbox's memory, which the renderer watches
(memory_watch.c: the kernel fails a read into memory it has protected) */
#define MAXIMUM_OPEN_BUNDLES 320
#define READ_BOUNCE_SIZE 0x10000
/* the shared profiles' folder (of tag_injector), the slot the one opened is
in, and an archive's magic, most files and largest file */
#define SHARED_FOLDER ".shared"
#define SHARED_PROFILE MAXIMUM_TAG_PROFILES
/* a saved Forge map's tags, unpacked from the map: their folder and slot */
#define BAKED_FOLDER ".baked"
#define BAKED_BUILDING "building"
#define BAKED_PROFILE (MAXIMUM_TAG_PROFILES + 1)
/* the game's own props (tools/prop_assets.py), unpacked from the data file
beside config.toml: their folder and slot */
#define PROPS_FOLDER ".props"
#define PROPS_PROFILE (MAXIMUM_TAG_PROFILES + 2)
#define PROPS_FILE "tag_props.bin"
#define SHARED_ID_LENGTH 32
#define ARCHIVE_MAGIC "OCETAGS1"
#define ARCHIVE_MAGIC_LENGTH 8
#define MAXIMUM_ARCHIVE_FILES (MAXIMUM_PROFILE_TAGS + 8)
#define MAXIMUM_ARCHIVE_FILE_SIZE 0x40000000UL
/* the host's multiplayer profile in its share, and what a client's copy of
a share it downloaded is named (after the host's names) */
#define SHARED_MULTIPLAYER_FILE "multiplayer.toml"
#define SHARED_CAMPAIGN_FILE "campaign.toml"
#define SHARED_IMPORTED_EXTENSION ".imported"
/* (its multiplayer and campaign profiles': the tag profile keeps the host's
name, in DOWNLOADED PROFILES) */
#define SHARED_COPY_SUFFIX " (downloaded)"

/* ---------- structures */

/* a tag's settings, by their keys in profile.toml (port_tag_profiles.h) */
static const char *const tag_option_keys[] = { "faction", "type", "class", "custom_type", "hud", "name",
	"failed", "pickup", "pickup_text", "third_person", "fit", "replace" };
#define TAG_OPTION_COUNT (sizeof(tag_option_keys) / sizeof(tag_option_keys[0]))
/* the settings a signature always counts (those after count only when set,
so a profile without them keeps the signature builds before them gave it) */
#define TAG_OPTION_SIGNED_ALWAYS 9

/* a profile's own settings (top-level keys of profile.toml): the body a level plays as while it plays: a biped's path, the hands
as "path#map", and "own" for the biped's own movement */
static const char *const body_keys[] = { "player_biped", "player_hands", "player_movement" };
#define BODY_KEY_COUNT (sizeof(body_keys) / sizeof(body_keys[0]))
#define MAXIMUM_BODY_LENGTH 320

/* an edit of a tag's values (the Tag Editor's: tag_editor.c), by its key */
struct tag_profile_edit
{
	char key[MAXIMUM_EDIT_KEY_LENGTH];
	double value;
};

struct tag_profile_tag
{
	char map[MAXIMUM_MAP_NAME_LENGTH];
	unsigned long group;
	char name[MAXIMUM_TAG_NAME_LENGTH];
	char file[MAXIMUM_FILE_NAME_LENGTH];
	int enabled;
	char options[TAG_OPTION_COUNT][MAXIMUM_OPTION_LENGTH];
	/* its edits, by key (allocated: NULL for none) */
	struct tag_profile_edit *edits;
	long edit_count;
	/* its bundle's bytes, as the scan found it (0: missing), its file's,
	and whether that is a tag file (port_tag_store.c) */
	unsigned long size;
	unsigned long file_size;
	/* (its file's modification time, seconds: port_tag_meta.c's) */
	unsigned long file_time;
	int stored;
	/* a stock tag: the campaign's, of no file (its map "stock"...) */
	int stock;
};

struct tag_profile
{
	char folder[MAXIMUM_FOLDER_LENGTH];
	char name[MAXIMUM_NAME_LENGTH];
	struct tag_profile_tag *tags;
	long tag_count;
	/* its pack's bytes, as the scan found them */
	unsigned long pack_size;
	/* its body's settings, by body_keys ("" for none) */
	char body[BODY_KEY_COUNT][MAXIMUM_BODY_LENGTH];
	/* its identity (port_tag_meta.h): a profile found by a scan's alone */
	struct port_tag_meta meta;
};

/* ---------- globals */

static struct
{
	/* the profiles found, then the shared profile opened (SHARED_PROFILE),
	the baked one (BAKED_PROFILE) and the props (PROPS_PROFILE) */
	struct tag_profile profiles[MAXIMUM_TAG_PROFILES + 3];
	long profile_count;
	int shared_open;
	int baked_open;
	int props_open;
	/* (the props are looked for once a run: 1 tried) */
	int props_tried;
	unsigned long scans;
	/* the downloaded profiles written to anyway: their own updates, and an
	earlier build's bundles stored again (port_tag_profiles_downloaded_writes) */
	int downloaded_writes;
	/* this install's account (its social code), which a profile made here is
	owned by: "" until the server says it (port_tag_profiles_owner_set) */
	char owner[PORT_TAG_META_CODE_LENGTH];
	/* the bundles a level reads from, whatever profiles are found meanwhile:
	a bundle's file, or a tag file's handle (port_tag_store.c), plus one
	(0: none) */
	FILE *open_bundles[MAXIMUM_OPEN_BUNDLES];
	long stored_bundles[MAXIMUM_OPEN_BUNDLES];
	unsigned char bounce[READ_BOUNCE_SIZE];
} port_tag_profiles;

/* ---------- private code */

static char lower(char character)
{
	return character >= 'A' && character <= 'Z' ? (char)(character - 'A' + 'a') : character;
}

static int names_compare_length(const char *first, const char *second, size_t length);
static unsigned long tag_signature(const struct tag_profile_tag *found);
static void shared_root(char *path, size_t size);
static void profile_meta_sync(struct tag_profile *profile, const char *root);
static int profile_locked(long profile);
static long downloaded_with_share(const char *share);
static void profile_folder_path(const struct tag_profile *profile, char *path, size_t size);

static int names_compare(const char *first, const char *second)
{
	for (; *first && lower(*first) == lower(*second); first++, second++)
	{
	}
	return (unsigned char)lower(*first) - (unsigned char)lower(*second);
}

static const char *profiles_root(char *path, size_t size)
{
	snprintf(path, size, "%s/tag_injector", platform_data_root());
	return path;
}

static void profile_path(const struct tag_profile *profile, const char *file, char *path, size_t size)
{
	char root[MAXIMUM_PATH_LENGTH];

	snprintf(path, size, "%s/%s%s%s", profiles_root(root, sizeof(root)), profile->folder, file ? "/" : "",
		file ? file : "");
}

static void text_copy(char *destination, size_t size, const char *source)
{
	snprintf(destination, size, "%s", source ? source : "");
}

/* a name made a file's or folder's: its letters, digits, spaces, dots, -
and _ (others are left out), without spaces at either end; 0 if none is
left */
static int file_name_clean(char *name)
{
	char *read = name;
	char *write = name;

	while (*read == ' ')
		read++;
	for (; *read; read++)
	{
		char character = *read;

		if ((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
			(character >= '0' && character <= '9') || character == ' ' || character == '_' || character == '-' ||
			(character == '.' && write > name))
			*write++ = character;
	}
	while (write > name && (write[-1] == ' ' || write[-1] == '.'))
		write--;
	*write = 0;
	return write != name;
}

/* a group as text ("weap"), and back */
static void group_text(unsigned long group, char text[5])
{
	int index;

	for (index = 0; index < 4; index++)
	{
		char character = (char)(group >> (24 - 8 * index));

		text[index] = character >= 0x20 && character < 0x7F ? character : '?';
	}
	text[4] = 0;
}

static int group_parse(const char *text, unsigned long *group)
{
	size_t length = strlen(text);
	size_t index;

	if (!length || length > 4)
		return 0;
	*group = 0;
	for (index = 0; index < 4; index++)
		*group = *group << 8 | (unsigned char)(index < length ? text[index] : ' ');
	return 1;
}

/* a value as a TOML basic string's characters, after what text holds (its
control characters escaped, which TOML reads back as they were) */
static void toml_string_append(char *text, size_t size, const char *value)
{
	size_t length = strlen(text);

	for (; *value && length + TOML_CHARACTER_LENGTH < size; value++)
	{
		unsigned char character = (unsigned char)*value;

		if (character < 0x20 || character == 0x7F)
		{
			snprintf(text + length, size - length, "\\u%04X", character);
			length += 6;
			continue;
		}
		if (character == '"' || character == '\\')
			text[length++] = '\\';
		text[length++] = (char)character;
	}
	text[length] = 0;
}

static const char *toml_text(toml_datum_t table, const char *key, const char *path)
{
	toml_datum_t value = toml_get(table, key);

	if (value.type == TOML_UNKNOWN)
		return NULL;
	if (value.type != TOML_STRING)
	{
		platform_log("tag injector: %s line %d: %s is not a string", path, value.lineno, key);
		return NULL;
	}
	return value.u.s;
}

/* a tag's setting's index, by its key, or -1 */
static int tag_option_index(const char *key)
{
	size_t index;

	for (index = 0; key && index < TAG_OPTION_COUNT; index++)
	{
		if (!strcmp(tag_option_keys[index], key))
			return (int)index;
	}
	return -1;
}

/* a setting's value as it is kept: its letters, digits, spaces, - and _
(a custom type's name and a tag's are typed), lower case but for
custom_type's, name's and pickup_text's; 0 if it is too long */
static int tag_option_clean(int option, const char *value, char *clean)
{
	int typed = !strcmp(tag_option_keys[option], "custom_type") || !strcmp(tag_option_keys[option], "name") ||
		!strcmp(tag_option_keys[option], "pickup_text");
	size_t length = 0;

	while (value && *value == ' ')
		value++;
	for (; value && *value; value++)
	{
		char character = *value;

		if (!((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
			(character >= '0' && character <= '9') || character == ' ' || character == '_' || character == '-'))
			continue;
		if (length + 1 >= MAXIMUM_OPTION_LENGTH)
			return 0;
		clean[length++] = typed ? character : lower(character);
	}
	while (length > 0 && clean[length - 1] == ' ')
		length--;
	clean[length] = 0;
	return 1;
}

/* whether an edit's key is one: lower case letters, digits, . and _, as
long as one is kept */
static int edit_key_valid(const char *key)
{
	size_t length;

	if (!key || !key[0])
		return 0;
	for (length = 0; key[length]; length++)
	{
		char character = key[length];

		if (length + 1 >= MAXIMUM_EDIT_KEY_LENGTH ||
			!((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') || character == '.' ||
			character == '_'))
			return 0;
	}
	return 1;
}

/* a tag's edit of a key, or NULL */
static struct tag_profile_edit *edit_find(struct tag_profile_tag *tag, const char *key)
{
	long index;

	for (index = 0; key && index < tag->edit_count; index++)
	{
		if (!strcmp(tag->edits[index].key, key))
			return &tag->edits[index];
	}
	return NULL;
}

/* a tag's edit of a key set to value, added if it has none; 0 if there is
no room */
static int edit_set(struct tag_profile_tag *tag, const char *key, double value)
{
	struct tag_profile_edit *found = edit_find(tag, key);

	if (!found)
	{
		struct tag_profile_edit *grown;

		if (tag->edit_count >= MAXIMUM_TAG_EDITS)
			return 0;
		grown = realloc(tag->edits, (size_t)(tag->edit_count + 1) * sizeof(*grown));
		if (!grown)
			return 0;
		tag->edits = grown;
		found = &tag->edits[tag->edit_count++];
		text_copy(found->key, sizeof(found->key), key);
	}
	found->value = value;
	return 1;
}

/* writes `size` bytes to the file `path`, whole: to a file beside it first,
which then takes its place (so that a write cut short leaves the file as it
was) */
static int file_write(const char *path, const void *bytes, unsigned long size)
{
	char temporary[MAXIMUM_PATH_LENGTH];
	int written;
#ifdef HALO_ARM64_GUEST
	FILE *file;
#endif

	if (snprintf(temporary, sizeof(temporary), "%s.new", path) >= (int)sizeof(temporary))
		return 0;
#ifdef HALO_ARM64_GUEST
	/* (the guest's own C library: SDL's are the host's) */
	file = fopen(temporary, "wb");
	if (!file)
		return 0;
	written = fwrite(bytes, 1, size, file) == size;
	written = fclose(file) == 0 && written;
	if (written)
		written = rename(temporary, path) == 0;
	if (!written)
		remove(temporary);
#else
	written = SDL_SaveFile(temporary, bytes, size);
	if (written)
		written = SDL_RenamePath(temporary, path);
	if (!written)
		SDL_RemovePath(temporary);
#endif
	return written;
}

/* a file put in another's place (port_tag_store.c's pack written again) */
static int file_replace(const char *from, const char *to)
{
#ifdef HALO_ARM64_GUEST
	return rename(from, to) == 0;
#else
	return SDL_RenamePath(from, to);
#endif
}

/* whether a file's name is a tag file's (port_tag_store.c) */
static int file_is_stored(const char *file)
{
	size_t length = strlen(file);
	size_t extension = strlen(PORT_TAG_STORE_EXTENSION);

	return length > extension && !strcmp(file + length - extension, PORT_TAG_STORE_EXTENSION);
}

static void profile_dispose(struct tag_profile *profile)
{
	long index;

	for (index = 0; profile->tags && index < profile->tag_count; index++)
		free(profile->tags[index].edits);
	free(profile->tags);
	port_tag_meta_dispose(&profile->meta);
	memset(profile, 0, sizeof(*profile));
}

/* reads the profile.toml of the profile in `folder`; 0 when it is not one */
static int profile_read(struct tag_profile *profile, const char *root, const char *folder)
{
	char path[MAXIMUM_PATH_LENGTH];
	size_t size = 0;
	char *text;
	toml_result_t result;
	toml_datum_t value;
	toml_datum_t tags;
	int index;

	memset(profile, 0, sizeof(*profile));
	text_copy(profile->folder, sizeof(profile->folder), folder);
	text_copy(profile->name, sizeof(profile->name), folder);
	snprintf(path, sizeof(path), "%s/%s/profile.toml", root, folder);
	text = config_file_read(path, &size);
	if (!text)
		return 0;
	result = toml_parse(text, (int)size);
	free(text);
	if (!result.ok)
	{
		platform_log("tag injector: %s: %s; it is not a profile", path, result.errmsg);
		toml_free(result);
		return 0;
	}
	value = toml_get(result.toptab, "format");
	if (value.type == TOML_INT64 && value.u.int64 > TAG_PROFILES_FORMAT)
	{
		platform_log("tag injector: %s is made for a later build (format %lld): it is not listed", path,
			(long long)value.u.int64);
		toml_free(result);
		return 0;
	}
	if (toml_text(result.toptab, "name", path) && toml_text(result.toptab, "name", path)[0])
		text_copy(profile->name, sizeof(profile->name), toml_text(result.toptab, "name", path));
	for (index = 0; index < (int)BODY_KEY_COUNT; index++)
	{
		const char *body = toml_text(result.toptab, body_keys[index], path);

		if (body && strlen(body) < MAXIMUM_BODY_LENGTH)
			text_copy(profile->body[index], sizeof(profile->body[index]), body);
	}
	tags = toml_get(result.toptab, "tags");
	if (tags.type == TOML_ARRAY && tags.u.arr.size > 0)
	{
		long count = tags.u.arr.size < MAXIMUM_PROFILE_TAGS ? tags.u.arr.size : MAXIMUM_PROFILE_TAGS;

		if (tags.u.arr.size > MAXIMUM_PROFILE_TAGS)
			platform_log("tag injector: %s: more than %d tags: those after them are left out", path,
				MAXIMUM_PROFILE_TAGS);
		profile->tags = calloc((size_t)count, sizeof(*profile->tags));
		for (index = 0; profile->tags && index < count; index++)
		{
			toml_datum_t entry = tags.u.arr.elem[index];
			struct tag_profile_tag *tag = &profile->tags[profile->tag_count];
			const char *map;
			const char *group;
			const char *name;
			const char *file;
			toml_datum_t enabled;
			toml_datum_t stock;
			char bundle_path[MAXIMUM_PATH_LENGTH];
			struct posix_file_information information;
			size_t option;

			if (entry.type != TOML_TABLE)
			{
				platform_log("tag injector: %s line %d: a tag is not a table", path, entry.lineno);
				continue;
			}
			map = toml_text(entry, "map", path);
			group = toml_text(entry, "group", path);
			name = toml_text(entry, "tag", path);
			file = toml_text(entry, "file", path);
			stock = toml_get(entry, "stock");
			tag->stock = stock.type == TOML_BOOLEAN && stock.u.boolean;
			if (tag->stock && !file)
				file = "";
			if (!group || !name || !file || !name[0] || !group_parse(group, &tag->group) ||
				strlen(name) >= sizeof(tag->name) || strlen(file) >= sizeof(tag->file))
			{
				platform_log("tag injector: %s line %d: a tag without its group, path or file", path, entry.lineno);
				continue;
			}
			text_copy(tag->map, sizeof(tag->map), map);
			text_copy(tag->name, sizeof(tag->name), name);
			text_copy(tag->file, sizeof(tag->file), tag->stock ? "" : file);
			/* (a bundle's file is beside profile.toml, never elsewhere; a stock
			tag has none) */
			if (!tag->stock && (strchr(tag->file, '/') || strchr(tag->file, '\\') || !strcmp(tag->file, "..") ||
				!file_name_clean(tag->file) || strcmp(tag->file, file)))
			{
				platform_log("tag injector: %s line %d: %s is not a file of the profile's folder", path,
					entry.lineno, file);
				continue;
			}
			enabled = toml_get(entry, "enabled");
			tag->enabled = enabled.type != TOML_BOOLEAN || enabled.u.boolean;
			for (option = 0; option < TAG_OPTION_COUNT; option++)
			{
				const char *value;

				/* (replace a boolean: kept as "true", or "") */
				if (!strcmp(tag_option_keys[option], "replace"))
				{
					toml_datum_t replace = toml_get(entry, "replace");

					text_copy(tag->options[option], sizeof(tag->options[option]),
						replace.type == TOML_BOOLEAN && replace.u.boolean ? "true" : "");
					continue;
				}
				value = toml_text(entry, tag_option_keys[option], path);

				if (value && !tag_option_clean((int)option, value, tag->options[option]))
				{
					platform_log("tag injector: %s line %d: %s is too long: it is left out", path, entry.lineno,
						tag_option_keys[option]);
					tag->options[option][0] = 0;
				}
			}
			/* (its edits: a table of numbers by key) */
			{
				toml_datum_t edits = toml_get(entry, "edits");
				int edit;

				if (edits.type != TOML_UNKNOWN && edits.type != TOML_TABLE)
					platform_log("tag injector: %s line %d: edits is not a table", path, edits.lineno);
				for (edit = 0; edits.type == TOML_TABLE && edit < edits.u.tab.size; edit++)
				{
					toml_datum_t number = edits.u.tab.value[edit];
					const char *key = edits.u.tab.key[edit];
					double value = number.type == TOML_FP64 ? number.u.fp64 :
						number.type == TOML_INT64 ? (double)number.u.int64 : 0.0;

					if (!edit_key_valid(key) || (number.type != TOML_FP64 && number.type != TOML_INT64) ||
						value != value || value > 1e9 || value < -1e9 || !edit_set(tag, key, value))
					{
						platform_log("tag injector: %s line %d: the edit %s is left out", path, number.lineno,
							key ? key : "?");
					}
				}
			}
			snprintf(bundle_path, sizeof(bundle_path), "%s/%s/%s", root, folder, tag->file);
			tag->stored = file_is_stored(tag->file);
			if (tag->stock)
				tag->stored = 0;
			else if (posix_stat(bundle_path, &information) == 0 && !(information.flags & _posix_file_is_directory))
			{
				tag->file_size = information.size_high ? 0xFFFFFFFFUL : information.size_low;
				tag->file_time = (unsigned long)information.modification_seconds;
				tag->size = tag->stored ? port_tag_store_bundle_size(bundle_path) : tag->file_size;
				if (!tag->size)
					platform_log("tag injector: %s is not a tag file this build reads", bundle_path);
			}
			else
				platform_log("tag injector: %s line %d: %s cannot be found (%s)", path, entry.lineno, bundle_path,
					strerror(errno));
			profile->tag_count++;
		}
	}
	{
		char folder_path[MAXIMUM_PATH_LENGTH];

		snprintf(folder_path, sizeof(folder_path), "%s/%s", root, folder);
		profile->pack_size = port_tag_store_pack_size(folder_path);
	}
	if (tags.type != TOML_UNKNOWN && tags.type != TOML_ARRAY)
	{
		platform_log("tag injector: %s line %d: tags is not a list of tags", path, tags.lineno);
	}
	toml_free(result);
	return 1;
}

/* a profile's profile.toml, as text (the caller's to free); NULL if there is
no room */
static char *profile_text(const struct tag_profile *profile)
{
	size_t capacity = 256 + BODY_KEY_COUNT * (MAXIMUM_BODY_LENGTH + 32) * TOML_CHARACTER_LENGTH +
		(size_t)profile->tag_count * (256 + (MAXIMUM_TAG_NAME_LENGTH + MAXIMUM_MAP_NAME_LENGTH +
		MAXIMUM_FILE_NAME_LENGTH + TAG_OPTION_COUNT * MAXIMUM_OPTION_LENGTH) * TOML_CHARACTER_LENGTH);
	char *text;
	long index;

	/* (and its tags' edits, each a line) */
	for (index = 0; index < profile->tag_count; index++)
		capacity += 32 + (size_t)profile->tags[index].edit_count * (MAXIMUM_EDIT_KEY_LENGTH + 40);
	text = malloc(capacity);
	int format = TAG_PROFILES_BUNDLES_FORMAT;

	if (!text)
		return NULL;
	for (index = 0; index < profile->tag_count; index++)
	{
		if (profile->tags[index].stored)
			format = TAG_PROFILES_FORMAT;
	}
	snprintf(text, capacity, "# the Tag Injector's profile (Settings > Gameplay > Tag Injector)\nname = \"");
	toml_string_append(text, capacity, profile->name);
	snprintf(text + strlen(text), capacity - strlen(text), "\"\nformat = %d\n", format);
	for (index = 0; index < (long)BODY_KEY_COUNT; index++)
	{
		if (!profile->body[index][0])
			continue;
		snprintf(text + strlen(text), capacity - strlen(text), "%s = \"", body_keys[index]);
		toml_string_append(text, capacity, profile->body[index]);
		snprintf(text + strlen(text), capacity - strlen(text), "\"\n");
	}
	for (index = 0; index < profile->tag_count; index++)
	{
		const struct tag_profile_tag *tag = &profile->tags[index];
		char group[5];
		size_t option;

		group_text(tag->group, group);
		snprintf(text + strlen(text), capacity - strlen(text), "\n[[tags]]\nmap = \"");
		toml_string_append(text, capacity, tag->map);
		snprintf(text + strlen(text), capacity - strlen(text), "\"\ngroup = \"");
		toml_string_append(text, capacity, group);
		snprintf(text + strlen(text), capacity - strlen(text), "\"\ntag = \"");
		toml_string_append(text, capacity, tag->name);
		snprintf(text + strlen(text), capacity - strlen(text), "\"\nfile = \"");
		toml_string_append(text, capacity, tag->file);
		snprintf(text + strlen(text), capacity - strlen(text), "\"\nenabled = %s\n", tag->enabled ? "true" : "false");
		if (tag->stock)
			snprintf(text + strlen(text), capacity - strlen(text), "stock = true\n");
		for (option = 0; option < TAG_OPTION_COUNT; option++)
		{
			if (!tag->options[option][0])
				continue;
			if (!strcmp(tag_option_keys[option], "replace"))
			{
				snprintf(text + strlen(text), capacity - strlen(text), "replace = true\n");
				continue;
			}
			snprintf(text + strlen(text), capacity - strlen(text), "%s = \"", tag_option_keys[option]);
			toml_string_append(text, capacity, tag->options[option]);
			snprintf(text + strlen(text), capacity - strlen(text), "\"\n");
		}
		/* (its edits last: a table of the tag's, after its own keys) */
		if (tag->edit_count)
		{
			long edit;

			snprintf(text + strlen(text), capacity - strlen(text), "\n[tags.edits]\n");
			for (edit = 0; edit < tag->edit_count; edit++)
			{
				snprintf(text + strlen(text), capacity - strlen(text), "\"%s\" = %.9g%s\n", tag->edits[edit].key,
					tag->edits[edit].value,
					/* (a whole number written as a float, as it was read) */
					tag->edits[edit].value == (double)(long long)tag->edits[edit].value ? ".0" : "");
			}
		}
	}
	return text;
}

/* writes a profile's profile.toml; 0 if it cannot be */
static int profile_write(const struct tag_profile *profile)
{
	char path[MAXIMUM_PATH_LENGTH];
	char *text = profile_text(profile);
	int written;

	if (!text)
		return 0;
	profile_path(profile, "profile.toml", path, sizeof(path));
	written = file_write(path, text, (unsigned long)strlen(text));
	if (!written)
		platform_log("tag injector: %s cannot be written", path);
	free(text);
	/* (a profile the scan found: its identity's tags as they are now) */
	if (written && profile >= port_tag_profiles.profiles &&
		profile < port_tag_profiles.profiles + port_tag_profiles.profile_count)
	{
		char root[MAXIMUM_PATH_LENGTH];

		profile_meta_sync((struct tag_profile *)profile, profiles_root(root, sizeof(root)));
	}
	return written;
}

static struct tag_profile *profile_get(long profile)
{
	if (profile == SHARED_PROFILE)
		return port_tag_profiles.shared_open ? &port_tag_profiles.profiles[SHARED_PROFILE] : NULL;
	if (profile == BAKED_PROFILE)
		return port_tag_profiles.baked_open ? &port_tag_profiles.profiles[BAKED_PROFILE] : NULL;
	if (profile == PROPS_PROFILE)
		return port_tag_profiles.props_open ? &port_tag_profiles.profiles[PROPS_PROFILE] : NULL;
	return profile >= 0 && profile < port_tag_profiles.profile_count ? &port_tag_profiles.profiles[profile] : NULL;
}

static struct tag_profile_tag *tag_get(long profile, long tag)
{
	struct tag_profile *found = profile_get(profile);

	return found && tag >= 0 && tag < found->tag_count ? &found->tags[tag] : NULL;
}

/* whether a file of that name is in the profile's folder */
static int profile_has_file(const struct tag_profile *profile, const char *file)
{
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;

	profile_path(profile, file, path, sizeof(path));
	return posix_stat(path, &information) == 0;
}

/* the bytes of a file of the profile's folder (0: none) */
static unsigned long profile_file_size(const struct tag_profile *profile, const char *file)
{
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;

	profile_path(profile, file, path, sizeof(path));
	return posix_stat(path, &information) == 0 && !information.size_high ? information.size_low : 0;
}

/* ---------- public code */

/* the share a build before the downloaded profiles copied into the profiles
as `folder` (" (online)"), as its marker beside the share says, into id: 0
for none */
static int shared_imported_from(const char *folder, char *id, size_t size)
{
	char root[MAXIMUM_PATH_LENGTH];
	char name[256];
	void *directory;
	int found = 0;
	size_t extension = strlen(SHARED_IMPORTED_EXTENSION);

	shared_root(root, sizeof(root));
	directory = posix_directory_open(root);
	while (!found && directory && posix_directory_next(directory, name, sizeof(name)))
	{
		char path[MAXIMUM_PATH_LENGTH];
		size_t length = strlen(name);
		size_t marked = 0;
		char *text;

		if (length <= extension || strcmp(name + length - extension, SHARED_IMPORTED_EXTENSION))
			continue;
		snprintf(path, sizeof(path), "%s/%s", root, name);
		text = config_file_read(path, &marked);
		if (text && marked == strlen(folder) && !memcmp(text, folder, marked))
		{
			snprintf(id, size, "%.*s", (int)(length - extension), name);
			found = 1;
		}
		free(text);
	}
	if (directory)
		posix_directory_close(directory);
	return found;
}

/* a profile's identity, read beside it, or made (port_tag_meta.c) */
static void profile_meta_sync(struct tag_profile *profile, const char *root)
{
	char folder_path[MAXIMUM_PATH_LENGTH];
	char share[64];
	struct port_tag_meta_seen *seen =
		profile->tag_count ? calloc((size_t)profile->tag_count, sizeof(*seen)) : NULL;
	char meta_path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;
	long index;

	if (profile->tag_count && !seen)
		return;
	for (index = 0; index < profile->tag_count; index++)
	{
		const struct tag_profile_tag *tag = &profile->tags[index];

		seen[index].group = tag->group;
		seen[index].name = tag->name;
		seen[index].map = tag->map;
		seen[index].stock = tag->stock;
		seen[index].settings = tag_signature(tag);
	}
	snprintf(folder_path, sizeof(folder_path), "%s/%s", root, profile->folder);
	/* (each tag's file as it is now: a tag just added or written again is
	not yet as the scan found it) */
	for (index = 0; index < profile->tag_count; index++)
	{
		const struct tag_profile_tag *tag = &profile->tags[index];
		char tag_path[MAXIMUM_PATH_LENGTH];

		if (tag->stock || !tag->file[0])
			continue;
		snprintf(tag_path, sizeof(tag_path), "%s/%s", folder_path, tag->file);
		if (posix_stat(tag_path, &information) == 0 && !(information.flags & _posix_file_is_directory))
		{
			seen[index].file_size = information.size_high ? 0xFFFFFFFFUL : information.size_low;
			seen[index].file_time = (unsigned long)information.modification_seconds;
		}
	}
	snprintf(meta_path, sizeof(meta_path), "%s/%s", folder_path, PORT_TAG_META_FILE);
	share[0] = 0;
	/* (an earlier build's copy of a share: only looked for once, as its meta
	is made) */
	if (posix_stat(meta_path, &information) != 0)
		shared_imported_from(profile->folder, share, sizeof(share));
	port_tag_meta_sync(&profile->meta, folder_path, profile->folder, seen, profile->tag_count,
		port_tag_profiles.owner, share);
	free(seen);
}

/* two profiles of one id: a folder copied whole, by an earlier build or by
hand. The one whose meta was written for another folder is the copy (the
later of the two when neither or both were), given an id of its own */
static void profiles_meta_split(const char *root)
{
	long first, second;

	for (first = 0; first < port_tag_profiles.profile_count; first++)
	{
		for (second = first + 1; second < port_tag_profiles.profile_count; second++)
		{
			struct tag_profile *one = &port_tag_profiles.profiles[first];
			struct tag_profile *other = &port_tag_profiles.profiles[second];
			struct tag_profile *copy;
			char folder_path[MAXIMUM_PATH_LENGTH];

			if (!one->meta.id[0] || strcmp(one->meta.id, other->meta.id))
				continue;
			/* (a downloaded profile is its owner's id: never split) */
			if (!strcmp(one->meta.origin, "downloaded") || !strcmp(other->meta.origin, "downloaded"))
				continue;
			copy = one->meta.moved && !other->meta.moved ? one : other;
			snprintf(folder_path, sizeof(folder_path), "%s/%s", root, copy->folder);
			port_tag_meta_split(&copy->meta, folder_path);
		}
	}
}

long port_tag_profiles_scan(void)
{
	char root[MAXIMUM_PATH_LENGTH];
	char name[256];
	void *directory;
	long index;

	for (index = 0; index < port_tag_profiles.profile_count; index++)
		profile_dispose(&port_tag_profiles.profiles[index]);
	port_tag_profiles.profile_count = 0;
	port_tag_profiles.scans++;
	directory = posix_directory_open(profiles_root(root, sizeof(root)));
	if (!directory)
		return 0;
	while (posix_directory_next(directory, name, sizeof(name)))
	{
		char path[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;
		struct tag_profile profile;

		snprintf(path, sizeof(path), "%s/%s", root, name);
		if (name[0] == '.' || strlen(name) >= MAXIMUM_FOLDER_LENGTH || port_tag_mp_profiles_folder_reserved(name) ||
			posix_stat(path, &information) != 0 ||
			!(information.flags & _posix_file_is_directory))
			continue;
		if (port_tag_profiles.profile_count == MAXIMUM_TAG_PROFILES)
		{
			platform_log("tag injector: more than %d profiles in %s: %s and those after it are left out",
				MAXIMUM_TAG_PROFILES, root, name);
			break;
		}
		if (!profile_read(&profile, root, name))
			continue;
		profile_meta_sync(&profile, root);
		/* (by name, alphabetically) */
		for (index = port_tag_profiles.profile_count;
			index > 0 && names_compare(port_tag_profiles.profiles[index - 1].name, profile.name) > 0; index--)
			port_tag_profiles.profiles[index] = port_tag_profiles.profiles[index - 1];
		port_tag_profiles.profiles[index] = profile;
		port_tag_profiles.profile_count++;
	}
	posix_directory_close(directory);
	profiles_meta_split(root);
	return port_tag_profiles.profile_count;
}

long port_tag_profiles_count(void)
{
	return port_tag_profiles.profile_count;
}

unsigned long port_tag_profiles_scans(void)
{
	return port_tag_profiles.scans;
}

const char *port_tag_profiles_name(long profile)
{
	return profile_get(profile) ? profile_get(profile)->name : "";
}

const char *port_tag_profiles_folder(long profile)
{
	return profile_get(profile) ? profile_get(profile)->folder : "";
}

long port_tag_profiles_find(const char *folder)
{
	long index;

	for (index = 0; folder && folder[0] && index < port_tag_profiles.profile_count; index++)
	{
		if (!names_compare(port_tag_profiles.profiles[index].folder, folder))
			return index;
	}
	return -1;
}

long port_tag_profiles_create(const char *name)
{
	char root[MAXIMUM_PATH_LENGTH];
	char base[MAXIMUM_FOLDER_LENGTH - 8];
	struct tag_profile profile;
	long index;
	int suffix;

	snprintf(base, sizeof(base), "%s", name ? name : "");
	if (!file_name_clean(base))
	{
		platform_log("tag injector: '%s' has no letter or digit to name a profile by", name ? name : "");
		return -1;
	}
	memset(&profile, 0, sizeof(profile));
	text_copy(profile.name, sizeof(profile.name), name);
	/* (a folder of its own: a name another profile's folder has is
	numbered, Brutes 2) */
	posix_make_directory(profiles_root(root, sizeof(root)));
	for (suffix = 1; suffix < 1000; suffix++)
	{
		char path[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;

		if (suffix == 1)
			snprintf(profile.folder, sizeof(profile.folder), "%s", base);
		else
			snprintf(profile.folder, sizeof(profile.folder), "%s %d", base, suffix);
		profile_path(&profile, NULL, path, sizeof(path));
		/* (not the multiplayer or campaign profiles' folder either) */
		if (posix_stat(path, &information) == 0 || port_tag_mp_profiles_folder_reserved(profile.folder))
			continue;
		if (posix_make_directory(path) != 0)
		{
			platform_log("tag injector: the folder %s cannot be made", path);
			return -1;
		}
		break;
	}
	if (suffix == 1000 || !profile_write(&profile))
		return -1;
	port_tag_profiles_scan();
	index = port_tag_profiles_find(profile.folder);
	platform_log("tag injector: made the profile %s (%s)", profile.name, profile.folder);
	return index;
}

/* copies a file, a chunk at a time (a profile's pack is large), beside its
copy first, through `buffer`; 0 if it cannot be */
static int file_copy_through(const char *from, const char *to, unsigned char *buffer, size_t buffer_size)
{
	char temporary[MAXIMUM_PATH_LENGTH];
	FILE *source;
	FILE *destination;
	int copied = 1;

	if (snprintf(temporary, sizeof(temporary), "%s.new", to) >= (int)sizeof(temporary))
		return 0;
	source = fopen(from, "rb");
	if (!source)
		return 0;
	destination = fopen(temporary, "wb");
	if (!destination)
	{
		fclose(source);
		return 0;
	}
	while (copied)
	{
		size_t count = fread(buffer, 1, buffer_size, source);

		if (!count)
		{
			copied = !ferror(source);
			break;
		}
		copied = fwrite(buffer, 1, count, destination) == count;
	}
	fclose(source);
	copied = fclose(destination) == 0 && copied && file_replace(temporary, to);
	if (!copied)
		remove(temporary);
	return copied;
}

static int file_copy(const char *from, const char *to)
{
	return file_copy_through(from, to, port_tag_profiles.bounce, sizeof(port_tag_profiles.bounce));
}

long port_tag_profiles_duplicate(long profile, const char *name)
{
	struct tag_profile *found = profile_get(profile);
	struct tag_profile copy;
	char folder[MAXIMUM_FOLDER_LENGTH];
	char from_folder[MAXIMUM_PATH_LENGTH];
	char to_folder[MAXIMUM_PATH_LENGTH];
	char file[256];
	struct tag_profile_tag *tags = NULL;
	/* (the original's identity: what the copy says it is a copy of) */
	struct port_tag_meta original;
	void *directory;
	long tag_count;
	long index;
	int copied = 1;
	char body[BODY_KEY_COUNT][MAXIMUM_BODY_LENGTH];

	if (!found)
		return -1;
	original = found->meta;
	original.tags = NULL;
	original.tag_count = 0;
	/* (the original's, kept while the scans below forget it) */
	memcpy(body, found->body, sizeof(body));
	tag_count = found->tag_count;
	if (tag_count)
	{
		tags = malloc((size_t)tag_count * sizeof(*tags));
		if (!tags)
			return -1;
		memcpy(tags, found->tags, (size_t)tag_count * sizeof(*tags));
		/* (and their edits, which the scans below let go with the original) */
		for (index = 0; index < tag_count; index++)
		{
			struct tag_profile_edit *edits = tags[index].edit_count ?
				malloc((size_t)tags[index].edit_count * sizeof(*edits)) : NULL;

			if (edits)
				memcpy(edits, tags[index].edits, (size_t)tags[index].edit_count * sizeof(*edits));
			tags[index].edits = edits;
			tags[index].edit_count = edits ? tags[index].edit_count : 0;
		}
	}
	text_copy(folder, sizeof(folder), found->folder);
	profile_path(found, NULL, from_folder, sizeof(from_folder));
	index = port_tag_profiles_create(name);
	if (index < 0)
	{
		free(tags);
		return -1;
	}
	/* (every file of its folder: its tag files, bundles and pack; its
	profile.toml is written with the copy's name) */
	profile_path(profile_get(index), NULL, to_folder, sizeof(to_folder));
	directory = posix_directory_open(from_folder);
	while (copied && directory && posix_directory_next(directory, file, sizeof(file)))
	{
		char from[MAXIMUM_PATH_LENGTH];
		char to[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;

		snprintf(from, sizeof(from), "%s/%s", from_folder, file);
		snprintf(to, sizeof(to), "%s/%s", to_folder, file);
		if (file[0] == '.' || !strcmp(file, "profile.toml") || !strcmp(file, PORT_TAG_META_FILE) ||
			!strcmp(file, SHARED_MULTIPLAYER_FILE) || !strcmp(file, SHARED_CAMPAIGN_FILE) ||
			posix_stat(from, &information) != 0 ||
			(information.flags & _posix_file_is_directory))
			continue;
		copied = file_copy(from, to);
		if (!copied)
			platform_log("tag injector: %s cannot be copied to %s", from, to);
	}
	if (directory)
		posix_directory_close(directory);
	copy = *profile_get(index);
	memcpy(copy.body, body, sizeof(body));
	copy.tags = tags;
	copy.tag_count = tag_count;
	copied = copied && profile_write(&copy);
	for (index = 0; index < tag_count; index++)
		free(tags[index].edits);
	free(tags);
	text_copy(file, sizeof(file), copy.folder);
	port_tag_profiles_scan();
	index = port_tag_profiles_find(file);
	if (!copied)
	{
		platform_log("tag injector: the profile %s could not be copied whole: its copy is deleted", folder);
		if (index >= 0)
			port_tag_profiles_delete(index);
		return -1;
	}
	/* (a copy of the original, everyone whose it was among its authors) */
	if (original.id[0] && profile_get(index))
	{
		char root[MAXIMUM_PATH_LENGTH];
		char copy_path[MAXIMUM_PATH_LENGTH];

		snprintf(copy_path, sizeof(copy_path), "%s/%s", profiles_root(root, sizeof(root)), profile_get(index)->folder);
		port_tag_meta_copied(&profile_get(index)->meta, copy_path, &original, port_tag_profiles.owner);
	}
	platform_log("tag injector: copied the profile %s to %s", folder, file);
	return index;
}

/* deletes a folder's files, then the folder: only what is in it, and
nothing below; 0 if the folder is still there */
static int folder_delete(const char *path)
{
	char name[256];
	void *directory = posix_directory_open(path);

	while (directory && posix_directory_next(directory, name, sizeof(name)))
	{
		char file[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;

		snprintf(file, sizeof(file), "%s/%s", path, name);
		if (posix_stat(file, &information) == 0 && !(information.flags & _posix_file_is_directory))
			remove(file);
	}
	if (directory)
		posix_directory_close(directory);
	return rmdir(path) == 0;
}

int port_tag_profiles_delete(long profile)
{
	struct tag_profile *found = profile_get(profile);
	char path[MAXIMUM_PATH_LENGTH];
	int deleted;

	if (!found || profile == SHARED_PROFILE)
		return 0;
	profile_path(found, NULL, path, sizeof(path));
	deleted = folder_delete(path);
	if (!deleted)
		platform_log("tag injector: the folder %s cannot be deleted", path);
	else
		platform_log("tag injector: deleted the profile %s", found->name);
	port_tag_profiles_scan();
	return deleted;
}

long port_tag_profiles_tag_count(long profile)
{
	return profile_get(profile) ? profile_get(profile)->tag_count : 0;
}

const char *port_tag_profiles_tag_map(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->map : "";
}

unsigned long port_tag_profiles_tag_group(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->group : 0;
}

const char *port_tag_profiles_tag_name(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->name : "";
}

unsigned long port_tag_profiles_tag_size(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->size : 0;
}

unsigned long port_tag_profiles_size(long profile)
{
	struct tag_profile *found = profile_get(profile);
	unsigned long total = found ? found->pack_size : 0;
	long index;

	for (index = 0; found && index < found->tag_count; index++)
		total += found->tags[index].file_size;
	return total;
}

int port_tag_profiles_tag_stored(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->stored : 0;
}

int port_tag_profiles_file_write(const char *path, const void *bytes, unsigned long size)
{
	return file_write(path, bytes, size);
}

int port_tag_profiles_file_replace(const char *from, const char *to)
{
	return file_replace(from, to);
}

int port_tag_profiles_tag_enabled(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->enabled : 0;
}

int port_tag_profiles_tag_set_enabled(long profile, long tag, int enabled)
{
	struct tag_profile_tag *found = tag_get(profile, tag);

	if (!found || profile_locked(profile))
		return 0;
	/* (turned on: tried again, whatever it failed by before) */
	if (enabled && found->options[tag_option_index("failed")][0])
	{
		found->options[tag_option_index("failed")][0] = 0;
		if (found->enabled)
		{
			port_tag_profiles.scans++;
			return profile_write(profile_get(profile));
		}
	}
	if (found->enabled == (enabled != 0))
		return 1;
	found->enabled = enabled != 0;
	port_tag_profiles.scans++;
	platform_log("tag injector: %s of the profile %s is %s", found->name, profile_get(profile)->name,
		found->enabled ? "on" : "off");
	return profile_write(profile_get(profile));
}

const char *port_tag_profiles_tag_option(long profile, long tag, const char *key)
{
	int option = tag_option_index(key);

	return tag_get(profile, tag) && option >= 0 ? tag_get(profile, tag)->options[option] : "";
}

int port_tag_profiles_tag_set_option(long profile, long tag, const char *key, const char *value)
{
	struct tag_profile_tag *found = tag_get(profile, tag);
	int option = tag_option_index(key);
	char clean[MAXIMUM_OPTION_LENGTH];

	if (!found || option < 0 || !tag_option_clean(option, value, clean) || profile_locked(profile))
		return 0;
	/* (replace a boolean: "true" for on in any word, else "") */
	if (!strcmp(key, "replace"))
		text_copy(clean, sizeof(clean),
			!strcmp(clean, "true") || !strcmp(clean, "on") || !strcmp(clean, "yes") || !strcmp(clean, "1") ? "true" : "");
	if (!strcmp(found->options[option], clean))
		return 1;
	text_copy(found->options[option], sizeof(found->options[option]), clean);
	port_tag_profiles.scans++;
	platform_log("tag injector: %s of the profile %s: %s = \"%s\"", found->name, profile_get(profile)->name, key,
		clean);
	return profile_write(profile_get(profile));
}

static int body_key_index(const char *key)
{
	size_t index;

	for (index = 0; key && index < BODY_KEY_COUNT; index++)
		if (!strcmp(key, body_keys[index]))
			return (int)index;
	return -1;
}

const char *port_tag_profiles_option(long profile, const char *key)
{
	struct tag_profile *found = profile_get(profile);
	int index = body_key_index(key);

	return found && index >= 0 ? found->body[index] : "";
}

int port_tag_profiles_set_option(long profile, const char *key, const char *value)
{
	struct tag_profile *found = profile_get(profile);
	int index = body_key_index(key);

	if (!found || index < 0 || (value && strlen(value) >= MAXIMUM_BODY_LENGTH))
		return 0;
	if (!strcmp(found->body[index], value ? value : ""))
		return 1;
	text_copy(found->body[index], sizeof(found->body[index]), value);
	port_tag_profiles.scans++;
	platform_log("tag injector: the profile %s: %s = \"%s\"", found->name, key, found->body[index]);
	return profile_write(found);
}

long port_tag_profiles_tag_edit_count(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->edit_count : 0;
}

const char *port_tag_profiles_tag_edit_key(long profile, long tag, long edit)
{
	struct tag_profile_tag *found = tag_get(profile, tag);

	return found && edit >= 0 && edit < found->edit_count ? found->edits[edit].key : "";
}

double port_tag_profiles_tag_edit_value(long profile, long tag, long edit)
{
	struct tag_profile_tag *found = tag_get(profile, tag);

	return found && edit >= 0 && edit < found->edit_count ? found->edits[edit].value : 0.0;
}

int port_tag_profiles_tag_edit_find(long profile, long tag, const char *key, double *value)
{
	struct tag_profile_tag *found = tag_get(profile, tag);
	struct tag_profile_edit *edit = found ? edit_find(found, key) : NULL;

	if (edit && value)
		*value = edit->value;
	return edit != NULL;
}

int port_tag_profiles_tag_set_edit(long profile, long tag, const char *key, double value)
{
	struct tag_profile_tag *found = tag_get(profile, tag);
	struct tag_profile_edit *edit;

	if (!found || !edit_key_valid(key) || value != value || value > 1e9 || value < -1e9 || profile_locked(profile))
		return 0;
	edit = edit_find(found, key);
	if (edit && edit->value == value)
		return 1;
	if (!edit_set(found, key, value))
	{
		platform_log("tag injector: %s of the profile %s has %d edits already", found->name,
			profile_get(profile)->name, MAXIMUM_TAG_EDITS);
		return 0;
	}
	port_tag_profiles.scans++;
	return profile_write(profile_get(profile));
}

/* takes out a tag's edits whose keys begin with `prefix` (exact: that are
it), writing the profile */
static int edits_clear(long profile, long tag, const char *prefix, int exact)
{
	struct tag_profile_tag *found = tag_get(profile, tag);
	size_t length = prefix ? strlen(prefix) : 0;
	long kept = 0;
	long index;

	if (!found || profile_locked(profile))
		return 0;
	for (index = 0; index < found->edit_count; index++)
	{
		if (exact ? !strcmp(found->edits[index].key, prefix ? prefix : "") :
			!strncmp(found->edits[index].key, prefix ? prefix : "", length))
			continue;
		found->edits[kept++] = found->edits[index];
	}
	if (kept == found->edit_count)
		return 1;
	found->edit_count = kept;
	port_tag_profiles.scans++;
	return profile_write(profile_get(profile));
}

int port_tag_profiles_tag_clear_edits(long profile, long tag, const char *prefix)
{
	return edits_clear(profile, tag, prefix, 0);
}

int port_tag_profiles_tag_clear_edit(long profile, long tag, const char *key)
{
	return edits_clear(profile, tag, key, 1);
}

static unsigned long tag_signature(const struct tag_profile_tag *found)
{
	unsigned long value = 2166136261UL;
	const unsigned char *byte;
	size_t index;
	long edit;

	if (!found)
		return 0;
	for (index = 0; index < TAG_OPTION_COUNT; index++)
	{
		if (index >= TAG_OPTION_SIGNED_ALWAYS && !found->options[index][0])
			continue;
		for (byte = (const unsigned char *)found->options[index]; *byte; byte++)
			value = (value ^ *byte) * 16777619UL & 0xFFFFFFFFUL;
		value = (value ^ 0xFF) * 16777619UL & 0xFFFFFFFFUL;
	}
	for (edit = 0; edit < found->edit_count; edit++)
	{
		char number[32];

		snprintf(number, sizeof(number), "=%.9g;", found->edits[edit].value);
		for (byte = (const unsigned char *)found->edits[edit].key; *byte; byte++)
			value = (value ^ *byte) * 16777619UL & 0xFFFFFFFFUL;
		for (byte = (const unsigned char *)number; *byte; byte++)
			value = (value ^ *byte) * 16777619UL & 0xFFFFFFFFUL;
	}
	return value;
}

unsigned long port_tag_profiles_tag_signature(long profile, long tag)
{
	return tag_signature(tag_get(profile, tag));
}

long port_tag_profiles_tag_find(long profile, unsigned long group, const char *name)
{
	struct tag_profile *found = profile_get(profile);
	const char *hash = name ? strrchr(name, '#') : NULL;
	long index;

	/* (its name as it is: a map's hands are kept as "path#map"; a stock tag's
path alone is the level's own tag, never it) */
	for (index = 0; found && name && index < found->tag_count; index++)
	{
		if (found->tags[index].group == group && !found->tags[index].stock &&
			!names_compare(found->tags[index].name, name))
			return index;
	}
	/* (a level's tag added beside its own of the path, "path#map": the
	profile's tag of that path and map) */
	for (index = 0; found && hash && hash[1] && index < found->tag_count; index++)
	{
		const struct tag_profile_tag *tag = &found->tags[index];

		if (tag->group == group && strlen(tag->name) == (size_t)(hash - name) &&
			!names_compare_length(tag->name, name, (size_t)(hash - name)) && !names_compare(tag->map, hash + 1))
			return index;
	}
	return -1;
}

long port_tag_profiles_tag_find_from(long profile, unsigned long group, const char *name, const char *map)
{
	struct tag_profile *found = profile_get(profile);
	long index;

	if (!map)
		return port_tag_profiles_tag_find(profile, group, name);
	for (index = 0; found && name && index < found->tag_count; index++)
	{
		if (found->tags[index].group == group && !names_compare(found->tags[index].name, name) &&
			!names_compare(found->tags[index].map, map))
			return index;
	}
	return -1;
}

int port_tag_profiles_tag_is_stock(long profile, long tag)
{
	return tag_get(profile, tag) ? tag_get(profile, tag)->stock : 0;
}

long port_tag_profiles_tag_add_stock(long profile, unsigned long group, const char *name)
{
	struct tag_profile *found = profile_get(profile);
	struct tag_profile_tag tag;
	struct tag_profile_tag *grown;
	int number;

	if (!found || profile == SHARED_PROFILE || profile == BAKED_PROFILE || profile == PROPS_PROFILE || !name ||
		!name[0] || strlen(name) >= sizeof(tag.name) || profile_locked(profile))
		return -1;
	if (found->tag_count >= MAXIMUM_PROFILE_TAGS)
	{
		platform_log("tag injector: the profile %s has %d tags already", found->name, MAXIMUM_PROFILE_TAGS);
		return -1;
	}
	memset(&tag, 0, sizeof(tag));
	tag.group = group;
	tag.enabled = 1;
	tag.stock = 1;
	text_copy(tag.name, sizeof(tag.name), name);
	/* (its map "stock", or "stock 2"... past the profile's of that path) */
	for (number = 1; number < 1000; number++)
	{
		if (number == 1)
			snprintf(tag.map, sizeof(tag.map), "stock");
		else
			snprintf(tag.map, sizeof(tag.map), "stock %d", number);
		if (port_tag_profiles_tag_find_from(profile, group, name, tag.map) < 0)
			break;
	}
	if (number == 1000)
		return -1;
	grown = realloc(found->tags, (size_t)(found->tag_count + 1) * sizeof(*grown));
	if (!grown)
		return -1;
	found->tags = grown;
	found->tags[found->tag_count++] = tag;
	port_tag_profiles.scans++;
	if (!profile_write(found))
		return -1;
	platform_log("tag injector: added the stock %s (%s) to the profile %s", tag.name, tag.map, found->name);
	return found->tag_count - 1;
}

/* lets go of the regions of a profile's pack that none of its tags has any
more (port_tag_store_collect) */
static void profile_collect(struct tag_profile *profile)
{
	char folder[MAXIMUM_PATH_LENGTH];
	const char **files = malloc((size_t)(profile->tag_count ? profile->tag_count : 1) * sizeof(*files));
	long index;

	if (!files)
		return;
	for (index = 0; index < profile->tag_count; index++)
		files[index] = profile->tags[index].file;
	profile_path(profile, NULL, folder, sizeof(folder));
	if (!port_tag_store_collect(folder, files, profile->tag_count))
		platform_log("tag injector: the pack of the profile %s is kept as it was", profile->name);
	profile->pack_size = port_tag_store_pack_size(folder);
	free(files);
}

int port_tag_profiles_tag_add(long profile, const char *map, unsigned long group, const char *name,
	const void *bundle, unsigned long size, unsigned long tags_size, const struct port_tag_store_region *regions,
	long region_count)
{
	struct tag_profile *found = profile_get(profile);
	struct tag_profile_tag tag;
	char path[MAXIMUM_PATH_LENGTH];
	char replaced[MAXIMUM_FILE_NAME_LENGTH];
	char group_name[5];
	char base[MAXIMUM_FILE_NAME_LENGTH - 24];
	const char *extension = regions ? PORT_TAG_STORE_EXTENSION : ".tagbundle";
	const char *leaf;
	unsigned long stored = size;
	long existing;
	int suffix;

	if (!found || !name || !name[0] || strlen(name) >= sizeof(tag.name) || !bundle || profile_locked(profile))
		return 0;
	if (found->tag_count >= MAXIMUM_PROFILE_TAGS && port_tag_profiles_tag_find_from(profile, group, name, map) < 0)
	{
		platform_log("tag injector: the profile %s has %d tags already", found->name, MAXIMUM_PROFILE_TAGS);
		return 0;
	}
	memset(&tag, 0, sizeof(tag));
	text_copy(tag.map, sizeof(tag.map), map);
	tag.group = group;
	text_copy(tag.name, sizeof(tag.name), name);
	tag.enabled = 1;
	tag.size = size;
	tag.stored = regions != NULL;
	replaced[0] = 0;
	/* (its file: the last part of its path and its group, numbered when
	another tag's has that name: carbine.weap.tagref) */
	group_text(group, group_name);
	file_name_clean(group_name);
	leaf = strrchr(name, '\\');
	snprintf(base, sizeof(base), "%s", leaf ? leaf + 1 : name);
	if (!file_name_clean(base))
		snprintf(base, sizeof(base), "tag");
	/* (of that map: another map's tag of the path is one of its own) */
	existing = port_tag_profiles_tag_find_from(profile, group, name, map);
	/* (the tag replaced keeps its file, unless it is kept otherwise now,
	whether it is on, and its settings) */
	if (existing >= 0)
	{
		text_copy(tag.file, sizeof(tag.file), found->tags[existing].file);
		tag.enabled = found->tags[existing].enabled;
		memcpy(tag.options, found->tags[existing].options, sizeof(tag.options));
		tag.edits = found->tags[existing].edits;
		tag.edit_count = found->tags[existing].edit_count;
		if (found->tags[existing].stored != tag.stored)
			text_copy(replaced, sizeof(replaced), found->tags[existing].file);
	}
	for (suffix = 1; (existing < 0 || replaced[0]) && suffix < 1000; suffix++)
	{
		if (suffix == 1)
			snprintf(tag.file, sizeof(tag.file), "%s.%s%s", base, group_name, extension);
		else
			snprintf(tag.file, sizeof(tag.file), "%s %d.%s%s", base, suffix, group_name, extension);
		if (!profile_has_file(found, tag.file))
			break;
	}
	if (suffix == 1000)
		return 0;
	profile_path(found, tag.file, path, sizeof(path));
	if (regions)
	{
		char folder[MAXIMUM_PATH_LENGTH];

		profile_path(found, NULL, folder, sizeof(folder));
		if (!port_tag_store_write(folder, tag.file, bundle, size, tags_size, regions, region_count, &stored))
			return 0;
	}
	else if (!file_write(path, bundle, size))
	{
		platform_log("tag injector: %s cannot be written", path);
		return 0;
	}
	tag.file_size = profile_file_size(found, tag.file);
	if (existing >= 0)
	{
		found->tags[existing] = tag;
	}
	else
	{
		struct tag_profile_tag *grown = realloc(found->tags, (size_t)(found->tag_count + 1) * sizeof(*grown));

		if (!grown)
		{
			remove(path);
			return 0;
		}
		found->tags = grown;
		found->tags[found->tag_count++] = tag;
	}
	if (!profile_write(found))
		return 0;
	/* (a bundle the tag file replaced goes; and the regions of the one a tag
	replaced that no other tag has) */
	if (replaced[0])
	{
		profile_path(found, replaced, path, sizeof(path));
		remove(path);
	}
	if (regions && existing >= 0)
		profile_collect(found);
	else if (regions)
	{
		char folder[MAXIMUM_PATH_LENGTH];

		profile_path(found, NULL, folder, sizeof(folder));
		found->pack_size = port_tag_store_pack_size(folder);
	}
	port_tag_profiles.scans++;
	platform_log("tag injector: added %s (%s) of %s to the profile %s, %lu bytes (%lu kept)", tag.name, group_name,
		tag.map, found->name, size, stored);
	return 1;
}

int port_tag_profiles_tag_remove(long profile, long tag)
{
	struct tag_profile *found = profile_get(profile);
	char path[MAXIMUM_PATH_LENGTH];

	if (!tag_get(profile, tag) || profile_locked(profile))
		return 0;
	profile_path(found, found->tags[tag].file, path, sizeof(path));
	platform_log("tag injector: took %s out of the profile %s", found->tags[tag].name, found->name);
	if (!found->tags[tag].file[0])
		path[0] = 0;
	free(found->tags[tag].edits);
	memmove(&found->tags[tag], &found->tags[tag + 1], (size_t)(found->tag_count - tag - 1) * sizeof(found->tags[0]));
	found->tag_count--;
	port_tag_profiles.scans++;
	if (!profile_write(found))
		return 0;
	/* (a stock tag has no file) */
	if (path[0])
		remove(path);
	profile_collect(found);
	return 1;
}

long port_tag_profiles_bundle_open(long profile, long tag, unsigned long *size)
{
	struct tag_profile_tag *found = tag_get(profile, tag);
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;
	long handle;

	*size = 0;
	if (!found)
		return -1;
	profile_path(profile_get(profile), found->file, path, sizeof(path));
	if (posix_stat(path, &information) != 0)
	{
		platform_log("tag injector: %s cannot be found (%s)", path, strerror(errno));
		return -1;
	}
	if ((information.flags & _posix_file_is_directory) || information.size_high || information.size_low > 0x7FFFFFFFUL)
	{
		platform_log("tag injector: %s is a folder, or larger than 2 GB", path);
		return -1;
	}
	for (handle = 0; handle < MAXIMUM_OPEN_BUNDLES &&
		(port_tag_profiles.open_bundles[handle] || port_tag_profiles.stored_bundles[handle]); handle++)
	{
	}
	if (handle == MAXIMUM_OPEN_BUNDLES)
	{
		platform_log("tag injector: more than %d bundles open: %s is left out", MAXIMUM_OPEN_BUNDLES, path);
		return -1;
	}
	if (found->stored)
	{
		char folder[MAXIMUM_PATH_LENGTH];
		long stored;

		profile_path(profile_get(profile), NULL, folder, sizeof(folder));
		stored = port_tag_store_open(folder, found->file, size);
		if (stored < 0)
		{
			platform_log("tag injector: %s cannot be opened", path);
			return -1;
		}
		port_tag_profiles.stored_bundles[handle] = stored + 1;
		return handle;
	}
	port_tag_profiles.open_bundles[handle] = fopen(path, "rb");
	if (!port_tag_profiles.open_bundles[handle])
	{
		platform_log("tag injector: %s cannot be opened (%s)", path, strerror(errno));
		return -1;
	}
	*size = information.size_low;
	return handle;
}

int port_tag_profiles_bundle_read_at(long handle, unsigned long offset, void *buffer, unsigned long size)
{
	FILE *file = handle >= 0 && handle < MAXIMUM_OPEN_BUNDLES ? port_tag_profiles.open_bundles[handle] : NULL;
	unsigned long done = 0;

	if (handle >= 0 && handle < MAXIMUM_OPEN_BUNDLES && port_tag_profiles.stored_bundles[handle])
		return port_tag_store_read(port_tag_profiles.stored_bundles[handle] - 1, offset, buffer, size);
	if (!file || offset > 0x7FFFFFFFUL || fseek(file, (long)offset, SEEK_SET) != 0)
		return 0;
	/* (the game reads from its main thread alone: one bounce buffer) */
	while (done < size)
	{
		unsigned long count = size - done < READ_BOUNCE_SIZE ? size - done : READ_BOUNCE_SIZE;

		if (fread(port_tag_profiles.bounce, 1, count, file) != count)
			return 0;
		memcpy((unsigned char *)buffer + done, port_tag_profiles.bounce, count);
		done += count;
	}
	return 1;
}

void port_tag_profiles_bundle_close(long handle)
{
	if (handle >= 0 && handle < MAXIMUM_OPEN_BUNDLES && port_tag_profiles.stored_bundles[handle])
	{
		port_tag_store_close(port_tag_profiles.stored_bundles[handle] - 1);
		port_tag_profiles.stored_bundles[handle] = 0;
		return;
	}
	if (handle < 0 || handle >= MAXIMUM_OPEN_BUNDLES || !port_tag_profiles.open_bundles[handle])
		return;
	fclose(port_tag_profiles.open_bundles[handle]);
	port_tag_profiles.open_bundles[handle] = NULL;
}

/* ---------- shared profiles (a network game's) */

/* whether an id names a shared profile: lowercase hexadecimal digits, or a
word of them (the host's while it builds one) */
static int shared_id_valid(const char *id)
{
	size_t length = id ? strlen(id) : 0;
	size_t index;

	if (!length || length > SHARED_ID_LENGTH)
		return 0;
	for (index = 0; index < length; index++)
	{
		if (!((id[index] >= '0' && id[index] <= '9') || (id[index] >= 'a' && id[index] <= 'z')))
			return 0;
	}
	return 1;
}

static void shared_root(char *path, size_t size)
{
	char root[MAXIMUM_PATH_LENGTH];

	snprintf(path, size, "%s/%s", profiles_root(root, sizeof(root)), SHARED_FOLDER);
}

void port_tag_profiles_shared_path(const char *name, char *path, unsigned long size)
{
	char root[MAXIMUM_PATH_LENGTH];

	shared_root(root, sizeof(root));
	snprintf(path, (size_t)size, "%s/%s", root, name ? name : "");
}

int port_tag_profiles_shared_folder_make(void)
{
	char root[MAXIMUM_PATH_LENGTH];
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;

	posix_make_directory(profiles_root(root, sizeof(root)));
	shared_root(path, sizeof(path));
	posix_make_directory(path);
	return posix_stat(path, &information) == 0 && (information.flags & _posix_file_is_directory);
}

int port_tag_profiles_shared(long profile)
{
	return profile == SHARED_PROFILE || profile == BAKED_PROFILE || profile == PROPS_PROFILE;
}

void port_tag_profiles_shared_close(void)
{
	if (port_tag_profiles.shared_open)
		profile_dispose(&port_tag_profiles.profiles[SHARED_PROFILE]);
	port_tag_profiles.shared_open = 0;
}

int port_tag_profiles_shared_present(const char *id)
{
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;

	if (!shared_id_valid(id))
		return 0;
	port_tag_profiles_shared_path(id, path, sizeof(path));
	snprintf(path + strlen(path), sizeof(path) - strlen(path), "/profile.toml");
	if (posix_stat(path, &information) == 0 && !(information.flags & _posix_file_is_directory))
		return 1;
	/* (a downloaded profile that is the share: share v2) */
	return downloaded_with_share(id) >= 0;
}

long port_tag_profiles_shared_open(const char *id)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	struct tag_profile profile;

	port_tag_profiles_shared_close();
	if (!shared_id_valid(id))
		return -1;
	profiles_root(root, sizeof(root));
	snprintf(folder, sizeof(folder), "%s/%s", SHARED_FOLDER, id);
	if (!profile_read(&profile, root, folder))
	{
		/* (the downloaded profile that is the share, else none) */
		long downloaded = downloaded_with_share(id);

		if (downloaded < 0 || !profile_read(&profile, root, port_tag_profiles.profiles[downloaded].folder))
			return -1;
	}
	port_tag_profiles.profiles[SHARED_PROFILE] = profile;
	port_tag_profiles.shared_open = 1;
	return SHARED_PROFILE;
}

int port_tag_profiles_shared_remove(const char *name)
{
	char path[MAXIMUM_PATH_LENGTH];

	if (!name || !name[0] || name[0] == '.' || strchr(name, '/') || strchr(name, '\\'))
		return 0;
	port_tag_profiles_shared_path(name, path, sizeof(path));
	return remove(path) == 0;
}

int port_tag_profiles_shared_delete(const char *id)
{
	char path[MAXIMUM_PATH_LENGTH];

	if (!shared_id_valid(id))
		return 0;
	if (port_tag_profiles.shared_open &&
		!strcmp(port_tag_profiles.profiles[SHARED_PROFILE].folder + strlen(SHARED_FOLDER) + 1, id))
		port_tag_profiles_shared_close();
	port_tag_profiles_shared_path(id, path, sizeof(path));
	return folder_delete(path);
}

static void archive_long(unsigned char *bytes, unsigned long value)
{
	bytes[0] = (unsigned char)value;
	bytes[1] = (unsigned char)(value >> 8);
	bytes[2] = (unsigned char)(value >> 16);
	bytes[3] = (unsigned char)(value >> 24);
}

static unsigned long archive_get_long(const unsigned char *bytes)
{
	return (unsigned long)bytes[0] | (unsigned long)bytes[1] << 8 | (unsigned long)bytes[2] << 16 |
		(unsigned long)bytes[3] << 24;
}

/* whether a name is one an archive may hold: a file of a profile's folder */
static int archive_name_valid(const char *name)
{
	char clean[MAXIMUM_FILE_NAME_LENGTH];

	if (!name[0] || name[0] == '.' || strlen(name) >= sizeof(clean) || strchr(name, '/') || strchr(name, '\\'))
		return 0;
	snprintf(clean, sizeof(clean), "%s", name);
	return file_name_clean(clean) && !strcmp(clean, name);
}

/* a file an archive is written with: its name, and its bytes in memory
(`bytes`) or in a file (`path`) */
struct archive_entry
{
	char name[MAXIMUM_FILE_NAME_LENGTH];
	char path[MAXIMUM_PATH_LENGTH];
	const char *bytes;
	unsigned long size;
};

static int archive_entries_compare(const void *first, const void *second)
{
	return strcmp(((const struct archive_entry *)first)->name, ((const struct archive_entry *)second)->name);
}

/* writes an archive of the entries (by name: the same files are the same
archive) to a file beside `archive`, then in its place; 0 if it cannot be */
static int archive_write_through(struct archive_entry *entries, long count, const char *archive,
	unsigned char *buffer, size_t buffer_size)
{
	char temporary[MAXIMUM_PATH_LENGTH];
	unsigned char header[8];
	long index;
	FILE *stream;
	int written;

	if (snprintf(temporary, sizeof(temporary), "%s.new", archive) >= (int)sizeof(temporary))
		return 0;
	qsort(entries, (size_t)count, sizeof(entries[0]), archive_entries_compare);
	stream = fopen(temporary, "wb");
	written = stream != NULL;
	if (written)
	{
		archive_long(header, (unsigned long)count);
		written = fwrite(ARCHIVE_MAGIC, 1, ARCHIVE_MAGIC_LENGTH, stream) == ARCHIVE_MAGIC_LENGTH &&
			fwrite(header, 1, 4, stream) == 4;
	}
	for (index = 0; written && index < count; index++)
	{
		size_t length = strlen(entries[index].name);

		archive_long(header, (unsigned long)length);
		archive_long(header + 4, entries[index].size);
		written = fwrite(header, 1, 4, stream) == 4 && fwrite(entries[index].name, 1, length, stream) == length &&
			fwrite(header + 4, 1, 4, stream) == 4;
	}
	for (index = 0; written && index < count; index++)
	{
		FILE *source;
		unsigned long left = entries[index].size;

		if (entries[index].bytes)
		{
			written = fwrite(entries[index].bytes, 1, entries[index].size, stream) == entries[index].size;
			continue;
		}
		source = fopen(entries[index].path, "rb");
		written = source != NULL;
		while (written && left)
		{
			size_t chunk = left < buffer_size ? (size_t)left : buffer_size;

			written = fread(buffer, 1, chunk, source) == chunk && fwrite(buffer, 1, chunk, stream) == chunk;
			left -= (unsigned long)chunk;
		}
		if (source)
			fclose(source);
	}
	if (stream)
		written = fclose(stream) == 0 && written;
	written = written && file_replace(temporary, archive);
	if (!written)
	{
		remove(temporary);
		platform_log("tag injector: the archive %s cannot be written", archive);
	}
	return written;
}

static int archive_write(struct archive_entry *entries, long count, const char *archive)
{
	return archive_write_through(entries, count, archive, port_tag_profiles.bounce, sizeof(port_tag_profiles.bounce));
}

/* an entry for a file, named `name` in the archive, if it is there */
static int archive_entry_path(struct archive_entry *entry, const char *name, const char *path)
{
	struct posix_file_information information;

	memset(entry, 0, sizeof(*entry));
	text_copy(entry->name, sizeof(entry->name), name);
	text_copy(entry->path, sizeof(entry->path), path);
	if (!archive_name_valid(name) || posix_stat(entry->path, &information) != 0 ||
		(information.flags & _posix_file_is_directory) || information.size_high ||
		information.size_low > MAXIMUM_ARCHIVE_FILE_SIZE)
		return 0;
	entry->size = information.size_low;
	return 1;
}

/* ... a file of a profile's folder */
static int archive_entry_file(struct archive_entry *entry, const struct tag_profile *profile, const char *file)
{
	char path[MAXIMUM_PATH_LENGTH];

	profile_path(profile, file, path, sizeof(path));
	return archive_entry_path(entry, file, path);
}

/* (port) a bundle's header (tag_bundle.h): its signature, and its flags'
"MCC's own content" (_tag_bundle_mcc_own_content_bit) */
#define BUNDLE_SIGNATURE 0x4245434FUL
#define BUNDLE_HEADER_FLAGS_OFFSET 8
#define BUNDLE_MCC_OWN_CONTENT_FLAG (1UL << 2)
/* (tag_bundle.h's _tag_bundle_mcc_bit: taken out of an MCC map) */
#define BUNDLE_MCC_FLAG (1UL << 1)

/* whether a profile's tag was taken out of an MCC map and holds MCC's own
content (a map not of the Steam Workshop, or pixels or samples of MCC's
shared resource maps: port/linux/game/mcc_tag_bundle.c), which its EULA
lets no one send to another machine: never in a network game's share or a
Forge map's bake, which every machine of the game reads */
static int tag_mcc_own_content(long profile, long tag)
{
	unsigned char header[BUNDLE_HEADER_FLAGS_OFFSET + 4];
	unsigned long size = 0;
	long handle = port_tag_profiles_bundle_open(profile, tag, &size);
	int own = 0;

	if (handle < 0)
		return 0;
	if (size >= sizeof(header) && port_tag_profiles_bundle_read_at(handle, 0, header, sizeof(header)))
		own = archive_get_long(header) == BUNDLE_SIGNATURE &&
			(archive_get_long(header + BUNDLE_HEADER_FLAGS_OFFSET) & BUNDLE_MCC_OWN_CONTENT_FLAG) != 0;
	port_tag_profiles_bundle_close(handle);
	return own;
}

int port_tag_profiles_tag_from_mcc(long profile, long tag)
{
	unsigned char header[BUNDLE_HEADER_FLAGS_OFFSET + 4];
	unsigned long size = 0;
	long handle;
	int kind = -1;

	if (port_tag_profiles_tag_is_stock(profile, tag) || (handle = port_tag_profiles_bundle_open(profile, tag, &size)) < 0)
		return -1;
	if (size >= sizeof(header) && port_tag_profiles_bundle_read_at(handle, 0, header, sizeof(header)) &&
		archive_get_long(header) == BUNDLE_SIGNATURE)
	{
		kind = (archive_get_long(header + BUNDLE_HEADER_FLAGS_OFFSET) & BUNDLE_MCC_FLAG) != 0;
	}
	port_tag_profiles_bundle_close(handle);
	return kind;
}

/* the tags of other groups the next share holds too (a multiplayer
profile's players' bipeds and hands): by their names, a map's hands also
as "path#map" (a tag of that path and map) */
#define MAXIMUM_SHARED_EXTRAS 16
static char shared_extras[MAXIMUM_SHARED_EXTRAS][MAXIMUM_TAG_NAME_LENGTH + 64];
static long shared_extra_count;

void port_tag_profiles_shared_extras_set(const char *const *names, long count)
{
	long index;

	shared_extra_count = 0;
	for (index = 0; names && index < count && shared_extra_count < MAXIMUM_SHARED_EXTRAS; index++)
	{
		if (names[index] && names[index][0])
			text_copy(shared_extras[shared_extra_count++], sizeof(shared_extras[0]), names[index]);
	}
}

static int names_compare_length(const char *first, const char *second, size_t length)
{
	size_t index;

	for (index = 0; index < length; index++)
	{
		if (lower(first[index]) != lower(second[index]))
			return 1;
		if (!first[index])
			return 0;
	}
	return 0;
}

static int shared_extra(const struct tag_profile_tag *tag)
{
	long index;

	for (index = 0; index < shared_extra_count; index++)
	{
		const char *name = shared_extras[index];
		const char *hash = strchr(name, '#');

		if (!names_compare(tag->name, name))
			return 1;
		if (hash && strlen(tag->name) == (size_t)(hash - name) && !names_compare_length(tag->name, name, (size_t)(hash - name)) &&
			!names_compare(tag->map, hash + 1))
			return 1;
	}
	return 0;
}

long port_tag_profiles_shared_build(long profile, unsigned long group, const char *multiplayer, const char *campaign,
	const char *archive)
{
	struct tag_profile *found = profile_get(profile);
	struct tag_profile shared;
	struct archive_entry *entries;
	char *text = NULL;
	long count = 0;
	long index;
	int written;

	if (!found || profile == SHARED_PROFILE)
		return 0;
	/* (its tags on of the group, their files there, each as it is: on, and
	not failed) */
	memset(&shared, 0, sizeof(shared));
	text_copy(shared.name, sizeof(shared.name), found->name);
	shared.tags = calloc((size_t)(found->tag_count ? found->tag_count : 1), sizeof(*shared.tags));
	entries = calloc((size_t)found->tag_count + 5, sizeof(*entries));
	if (!shared.tags || !entries)
	{
		free(shared.tags);
		free(entries);
		return 0;
	}
	for (index = 0; index < found->tag_count; index++)
	{
		struct tag_profile_tag *tag = &found->tags[index];
		long other;

		if (!tag->enabled || (group && tag->group != group && !shared_extra(tag)) || (!tag->size && !tag->stock))
			continue;
		/* (a stock tag's settings and edits alone: every machine copies it
		from its own campaign maps) */
		if (tag->stock)
		{
			shared.tags[shared.tag_count] = *tag;
			shared.tags[shared.tag_count].options[tag_option_index("failed")][0] = 0;
			shared.tag_count++;
			continue;
		}
		if (tag_mcc_own_content(profile, index))
		{
			platform_log("tag injector: %s is MCC's own content, which stays on this machine: it is left out of the "
				"network game's share", tag->name);
			continue;
		}
		if (!archive_entry_file(&entries[count], found, tag->file))
			continue;
		/* (a file two tags name, once) */
		for (other = 0; other < count && strcmp(entries[other].name, tag->file); other++)
		{
		}
		if (other == count)
			count++;
		shared.tags[shared.tag_count] = *tag;
		shared.tags[shared.tag_count].enabled = 1;
		shared.tags[shared.tag_count].options[tag_option_index("failed")][0] = 0;
		shared.tag_count++;
	}
	/* (and the pack they share, with its index, as they are: none of it
	compressed again) */
	if (shared.tag_count)
	{
		count += archive_entry_file(&entries[count], found, "tags.pack");
		count += archive_entry_file(&entries[count], found, "tags.index");
		/* (and the multiplayer or campaign profile played, which a client
		takes a copy of) */
		if (multiplayer && multiplayer[0])
			count += archive_entry_path(&entries[count], SHARED_MULTIPLAYER_FILE, multiplayer);
		if (campaign && campaign[0])
			count += archive_entry_path(&entries[count], SHARED_CAMPAIGN_FILE, campaign);
		text = profile_text(&shared);
	}
	written = text != NULL;
	if (written)
	{
		memset(&entries[count], 0, sizeof(entries[count]));
		text_copy(entries[count].name, sizeof(entries[count].name), "profile.toml");
		entries[count].bytes = text;
		entries[count].size = (unsigned long)strlen(text);
		count++;
		written = archive_write(entries, count, archive);
	}
	free(text);
	free(entries);
	free(shared.tags);
	return written ? shared.tag_count : 0;
}

/* ---------- a profile's files on the community server (tag_files_upload.c,
tag_rebuild.c): its folder as a network game's share has it */

long port_tag_profiles_upload_files(long profile, const char *toml_path, char (*names)[128], char (*paths)[1024],
	unsigned long *sizes, long maximum, long *left_out)
{
	struct tag_profile *found = profile_get(profile);
	struct tag_profile shared;
	struct archive_entry entry;
	char *text;
	long count = 0;
	long index;

	*left_out = 0;
	if (!found || profile == SHARED_PROFILE || maximum < 4)
		return -1;
	memset(&shared, 0, sizeof(shared));
	text_copy(shared.name, sizeof(shared.name), found->name);
	shared.tags = calloc((size_t)(found->tag_count ? found->tag_count : 1), sizeof(*shared.tags));
	if (!shared.tags)
		return -1;
	/* (its tags on, as port_tag_profiles_shared_build shares them: a stock
	tag's settings alone; MCC's own content never) */
	for (index = 0; index < found->tag_count; index++)
	{
		struct tag_profile_tag *tag = &found->tags[index];
		long other;

		if (!tag->enabled || (!tag->size && !tag->stock))
			continue;
		if (!tag->stock && tag_mcc_own_content(profile, index))
		{
			(*left_out)++;
			continue;
		}
		if (!tag->stock)
		{
			if (count >= maximum - 3 || !archive_entry_file(&entry, found, tag->file))
				continue;
			for (other = 0; other < count && strcmp(names[other], entry.name); other++)
			{
			}
			if (other == count)
			{
				text_copy(names[count], 128, entry.name);
				text_copy(paths[count], 1024, entry.path);
				sizes[count] = entry.size;
				count++;
			}
		}
		shared.tags[shared.tag_count] = *tag;
		shared.tags[shared.tag_count].enabled = 1;
		shared.tags[shared.tag_count].options[tag_option_index("failed")][0] = 0;
		shared.tag_count++;
	}
	if (!shared.tag_count)
	{
		free(shared.tags);
		return 0;
	}
	/* (the pack they share and its index, as they are) */
	if (archive_entry_file(&entry, found, "tags.pack"))
	{
		text_copy(names[count], 128, entry.name);
		text_copy(paths[count], 1024, entry.path);
		sizes[count++] = entry.size;
	}
	if (archive_entry_file(&entry, found, "tags.index"))
	{
		text_copy(names[count], 128, entry.name);
		text_copy(paths[count], 1024, entry.path);
		sizes[count++] = entry.size;
	}
	/* (and a profile.toml of them alone, written where it is read from) */
	text = profile_text(&shared);
	free(shared.tags);
	if (!text || !file_write(toml_path, text, (unsigned long)strlen(text)))
	{
		free(text);
		return -1;
	}
	text_copy(names[count], 128, "profile.toml");
	text_copy(paths[count], 1024, toml_path);
	sizes[count++] = (unsigned long)strlen(text);
	free(text);
	return count;
}

int port_tag_profiles_file_read_at(const char *path, unsigned long offset, void *buffer, unsigned long size)
{
	FILE *stream = fopen(path, "rb");
	int read;

	if (!stream)
		return 0;
	read = fseek(stream, (long)offset, SEEK_SET) == 0 && fread(buffer, 1, size, stream) == size;
	fclose(stream);
	return read;
}

/* (a file's hash taken a step at a time) */
struct file_hash_state
{
	FILE *stream;
	crypto_blake2b_ctx context;
};

void *port_tag_profiles_file_hash_begin(const char *path)
{
	struct file_hash_state *state = calloc(1, sizeof(*state));

	if (!state)
		return NULL;
	state->stream = fopen(path, "rb");
	if (!state->stream)
	{
		free(state);
		return NULL;
	}
	crypto_blake2b_init(&state->context, 16);
	return state;
}

int port_tag_profiles_file_hash_step(void *opaque, unsigned long step, char *digits, unsigned long size)
{
	struct file_hash_state *state = opaque;
	unsigned char chunk[0x10000];
	unsigned long done = 0;

	if (!state || !state->stream || size < 33)
		return -1;
	while (done < step)
	{
		size_t count = fread(chunk, 1, sizeof(chunk), state->stream);

		if (!count)
		{
			unsigned char hash[16];
			int index;

			if (ferror(state->stream))
				return -1;
			crypto_blake2b_final(&state->context, hash);
			for (index = 0; index < 16; index++)
				snprintf(digits + index * 2, 3, "%02x", hash[index]);
			return 1;
		}
		crypto_blake2b_update(&state->context, chunk, count);
		done += (unsigned long)count;
	}
	return 0;
}

void port_tag_profiles_file_hash_end(void *opaque)
{
	struct file_hash_state *state = opaque;

	if (!state)
		return;
	if (state->stream)
		fclose(state->stream);
	free(state);
}

/* the marker beside a share a client took a copy of (shared_imported_path's) */
static void shared_imported_path(const char *id, char *path, size_t size);

int port_tag_profiles_shared_files_begin(const char *id)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_PATH_LENGTH];
	char marker[MAXIMUM_PATH_LENGTH];

	if (!shared_id_valid(id) || !strcmp(id, "host"))
		return 0;
	if (port_tag_profiles.shared_open &&
		!strcmp(port_tag_profiles.profiles[SHARED_PROFILE].folder + strlen(SHARED_FOLDER) + 1, id))
		port_tag_profiles_shared_close();
	posix_make_directory(profiles_root(root, sizeof(root)));
	snprintf(folder, sizeof(folder), "%s/%s", root, SHARED_FOLDER);
	posix_make_directory(folder);
	port_tag_profiles_shared_path(id, folder, sizeof(folder));
	folder_delete(folder);
	/* (copied again into the profiles once whole: port_tag_profiles_shared_import) */
	shared_imported_path(id, marker, sizeof(marker));
	remove(marker);
	return posix_make_directory(folder) == 0;
}

int port_tag_profiles_shared_file_write(const char *id, const char *name, unsigned long offset, const void *bytes,
	unsigned long size)
{
	char path[MAXIMUM_PATH_LENGTH];
	size_t length;
	FILE *stream;
	int written;

	if (!shared_id_valid(id) || !archive_name_valid(name))
		return 0;
	port_tag_profiles_shared_path(id, path, sizeof(path));
	length = strlen(path);
	snprintf(path + length, sizeof(path) - length, "/%s", name);
	stream = fopen(path, offset ? "r+b" : "wb");
	if (!stream)
		return 0;
	written = fseek(stream, (long)offset, SEEK_SET) == 0 && (!size || fwrite(bytes, 1, size, stream) == size);
	written = fclose(stream) == 0 && written;
	return written;
}

/* an archive unpacked into the folder `id` of the shared, baked (1) or props
(2) profiles */
static int archive_unpack(const char *archive, const char *id, int baked)
{
	const char *kind_folder = baked == 2 ? PROPS_FOLDER : baked ? BAKED_FOLDER : SHARED_FOLDER;

	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_PATH_LENGTH];
	unsigned char header[ARCHIVE_MAGIC_LENGTH + 4];
	char *names[MAXIMUM_ARCHIVE_FILES];
	unsigned long sizes[MAXIMUM_ARCHIVE_FILES];
	unsigned long total = 0;
	long count = 0;
	long index;
	FILE *stream;
	int unpacked;

	if (!shared_id_valid(id))
		return 0;
	stream = fopen(archive, "rb");
	if (!stream)
		return 0;
	unpacked = fread(header, 1, sizeof(header), stream) == sizeof(header) &&
		!memcmp(header, ARCHIVE_MAGIC, ARCHIVE_MAGIC_LENGTH);
	if (unpacked)
	{
		count = (long)archive_get_long(header + ARCHIVE_MAGIC_LENGTH);
		unpacked = count > 0 && count <= MAXIMUM_ARCHIVE_FILES;
		if (!unpacked)
			count = 0;
	}
	for (index = 0; index < count; index++)
		names[index] = NULL;
	for (index = 0; unpacked && index < count; index++)
	{
		unsigned char field[4];
		unsigned long length;

		unpacked = fread(field, 1, 4, stream) == 4;
		length = unpacked ? archive_get_long(field) : 0;
		unpacked = unpacked && length > 0 && length < MAXIMUM_FILE_NAME_LENGTH;
		names[index] = unpacked ? calloc(length + 1, 1) : NULL;
		unpacked = names[index] && fread(names[index], 1, length, stream) == length && fread(field, 1, 4, stream) == 4 &&
			archive_name_valid(names[index]);
		sizes[index] = unpacked ? archive_get_long(field) : 0;
		unpacked = unpacked && sizes[index] <= MAXIMUM_ARCHIVE_FILE_SIZE && total + sizes[index] >= total;
		total += sizes[index];
	}
	/* (each name once, and a profile among them) */
	for (index = 0; unpacked && index < count; index++)
	{
		long other;

		for (other = 0; unpacked && other < index; other++)
			unpacked = strcmp(names[index], names[other]) != 0;
	}
	for (index = 0; unpacked && index < count && strcmp(names[index], "profile.toml"); index++)
	{
	}
	unpacked = unpacked && index < count;
	/* (into the id's folder, made anew: deleted again unless it is whole) */
	if (!baked && port_tag_profiles.shared_open &&
		!strcmp(port_tag_profiles.profiles[SHARED_PROFILE].folder + strlen(SHARED_FOLDER) + 1, id))
		port_tag_profiles_shared_close();
	if (baked == 1 && port_tag_profiles.baked_open &&
		!strcmp(port_tag_profiles.profiles[BAKED_PROFILE].folder + strlen(BAKED_FOLDER) + 1, id))
		port_tag_profiles_baked_close();
	posix_make_directory(profiles_root(root, sizeof(root)));
	snprintf(folder, sizeof(folder), "%s/%s", root, kind_folder);
	posix_make_directory(folder);
	if (baked)
		snprintf(folder, sizeof(folder), "%s/%s/%s", root, kind_folder, id);
	else
		port_tag_profiles_shared_path(id, folder, sizeof(folder));
	folder_delete(folder);
	unpacked = unpacked && posix_make_directory(folder) == 0;
	for (index = 0; unpacked && index < count; index++)
	{
		char path[MAXIMUM_PATH_LENGTH];
		FILE *destination;
		unsigned long left = sizes[index];

		snprintf(path, sizeof(path), "%s/%s", folder, names[index]);
		destination = fopen(path, "wb");
		unpacked = destination != NULL;
		while (unpacked && left)
		{
			size_t chunk = left < sizeof(port_tag_profiles.bounce) ? (size_t)left : sizeof(port_tag_profiles.bounce);

			unpacked = fread(port_tag_profiles.bounce, 1, chunk, stream) == chunk &&
				fwrite(port_tag_profiles.bounce, 1, chunk, destination) == chunk;
			left -= (unsigned long)chunk;
		}
		if (destination)
			unpacked = fclose(destination) == 0 && unpacked;
	}
	/* (nothing after the last file) */
	unpacked = unpacked && fgetc(stream) == EOF;
	fclose(stream);
	for (index = 0; index < count; index++)
		free(names[index]);
	if (!unpacked)
	{
		folder_delete(folder);
		platform_log("tag injector: the archive %s is not one", archive);
	}
	return unpacked;
}

int port_tag_profiles_shared_unpack(const char *archive, const char *id)
{
	return archive_unpack(archive, id, 0);
}

/* ---------- baked profiles (a saved Forge map's tags: forge_runtime_tags.c) */

static void baked_path(const char *name, char *path, size_t size)
{
	char root[MAXIMUM_PATH_LENGTH];

	snprintf(path, size, "%s/%s/%s", profiles_root(root, sizeof(root)), BAKED_FOLDER, name ? name : "");
}

void port_tag_profiles_baked_close(void)
{
	if (port_tag_profiles.baked_open)
		profile_dispose(&port_tag_profiles.profiles[BAKED_PROFILE]);
	port_tag_profiles.baked_open = 0;
}

int port_tag_profiles_baked_present(const char *id)
{
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;

	if (!shared_id_valid(id))
		return 0;
	baked_path(id, path, sizeof(path));
	return posix_stat(path, &information) == 0 && (information.flags & _posix_file_is_directory);
}

long port_tag_profiles_baked_open(const char *id)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	struct tag_profile profile;

	port_tag_profiles_baked_close();
	if (!shared_id_valid(id))
		return -1;
	profiles_root(root, sizeof(root));
	snprintf(folder, sizeof(folder), "%s/%s", BAKED_FOLDER, id);
	if (!profile_read(&profile, root, folder))
		return -1;
	port_tag_profiles.profiles[BAKED_PROFILE] = profile;
	port_tag_profiles.baked_open = 1;
	return BAKED_PROFILE;
}

int port_tag_profiles_baked_unpack(const char *archive, const char *id)
{
	return archive_unpack(archive, id, 1);
}

void port_tag_profiles_baked_scratch_path(char *path, unsigned long size)
{
	char root[MAXIMUM_PATH_LENGTH];

	posix_make_directory(profiles_root(root, sizeof(root)));
	baked_path(NULL, path, (size_t)size);
	posix_make_directory(path);
	baked_path("scratch.tagshare", path, (size_t)size);
}

/* ---------- the game's own props (tools/prop_assets.py: Firefight's and Forge's) */

long port_tag_profiles_props_open(void)
{
	char archive[MAXIMUM_PATH_LENGTH];
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	char id[24];
	char path[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;
	struct tag_profile profile;
	unsigned long low = 0x811C9DC5UL;
	unsigned long high = 0x9E3779B9UL;
	unsigned long size = 0;
	FILE *stream;
	size_t part;

	if (port_tag_profiles.props_open)
		return PROPS_PROFILE;
	if (port_tag_profiles.props_tried)
		return -1;
	port_tag_profiles.props_tried = 1;
	/* (the data file beside config.toml, named by its bytes: a build's new
	props are unpacked anew, into a folder of their own) */
	config_folder(archive, sizeof(archive));
	snprintf(archive + strlen(archive), sizeof(archive) - strlen(archive), "%s", PROPS_FILE);
	stream = fopen(archive, "rb");
	if (!stream)
	{
		platform_log("tag injector: the props' file %s cannot be read: Firefight and Forge go without them", archive);
		return -1;
	}
	while ((part = fread(port_tag_profiles.bounce, 1, sizeof(port_tag_profiles.bounce), stream)) > 0)
	{
		size_t index;

		for (index = 0; index < part; index++)
		{
			low = ((low ^ port_tag_profiles.bounce[index]) * 16777619UL) & 0xFFFFFFFFUL;
			high = ((high + port_tag_profiles.bounce[index]) * 2654435761UL) & 0xFFFFFFFFUL;
		}
		size += (unsigned long)part;
	}
	fclose(stream);
	snprintf(id, sizeof(id), "%08lx%08lx", high, low);
	profiles_root(root, sizeof(root));
	snprintf(path, sizeof(path), "%s/%s/%s/profile.toml", root, PROPS_FOLDER, id);
	if (posix_stat(path, &information) != 0)
	{
		/* (an earlier build's go) */
		snprintf(path, sizeof(path), "%s/%s", root, PROPS_FOLDER);
		folder_delete(path);
		if (!archive_unpack(archive, id, 2))
		{
			platform_log("tag injector: the props' file %s cannot be unpacked", archive);
			return -1;
		}
	}
	snprintf(folder, sizeof(folder), "%s/%s", PROPS_FOLDER, id);
	if (!profile_read(&profile, root, folder))
	{
		platform_log("tag injector: the props in %s/%s cannot be read", root, folder);
		return -1;
	}
	port_tag_profiles.profiles[PROPS_PROFILE] = profile;
	port_tag_profiles.props_open = 1;
	platform_log("tag injector: the props (%lu bytes, %ld tags) are in %s/%s", size, profile.tag_count, root, folder);
	return PROPS_PROFILE;
}

int port_tag_profiles_tag_mcc_own(long profile, long tag)
{
	return tag_mcc_own_content(profile, tag);
}

/* (keep_mcc_own: a level's own copy, on this machine alone, of the tags a
saved map names but could not bake: port_tag_profiles_baked_build_local) */
static long baked_build(const long *profiles, const long *tags, long count, const char *archive, int keep_mcc_own)
{
	char folder[MAXIMUM_PATH_LENGTH];
	struct tag_profile baked;
	struct archive_entry *entries;
	char *text = NULL;
	long entry_count = 0;
	long index;
	int written;

	if (count <= 0)
		return 0;
	memset(&baked, 0, sizeof(baked));
	text_copy(baked.name, sizeof(baked.name), "Baked tags");
	snprintf(baked.folder, sizeof(baked.folder), "%s/%s", BAKED_FOLDER, BAKED_BUILDING);
	baked.tags = calloc((size_t)count, sizeof(*baked.tags));
	entries = calloc((size_t)count + 3, sizeof(*entries));
	if (!baked.tags || !entries)
	{
		free(baked.tags);
		free(entries);
		return 0;
	}
	baked_path(BAKED_BUILDING, folder, sizeof(folder));
	folder_delete(folder);
	posix_make_directory(folder);
	/* (each tag copied, so what they share is once in the new pack and what
	no placed object uses is left behind) */
	for (index = 0; index < count; index++)
	{
		struct tag_profile *source = profile_get(profiles[index]);
		struct tag_profile_tag *tag = tag_get(profiles[index], tags[index]);
		char from[MAXIMUM_PATH_LENGTH];
		char path[MAXIMUM_PATH_LENGTH];
		unsigned long stored = 0;
		long other;
		int copied;

		if (!source || !tag || (!tag->size && !tag->stock))
			continue;
		/* (a stock tag: its settings and edits, of no file) */
		if (tag->stock)
		{
			for (other = 0; other < baked.tag_count && (!baked.tags[other].stock || baked.tags[other].group != tag->group ||
				names_compare(baked.tags[other].name, tag->name) || names_compare(baked.tags[other].map, tag->map)); other++)
			{
			}
			if (other == baked.tag_count)
			{
				baked.tags[baked.tag_count] = *tag;
				baked.tags[baked.tag_count].enabled = 1;
				baked.tags[baked.tag_count].options[tag_option_index("failed")][0] = 0;
				baked.tag_count++;
			}
			continue;
		}
		if (!keep_mcc_own && tag_mcc_own_content(profiles[index], tags[index]))
		{
			platform_log("tag injector: %s is MCC's own content, which stays on this machine: it is not baked into "
				"the map", tag->name);
			continue;
		}
		for (other = 0; other < baked.tag_count && strcmp(baked.tags[other].file, tag->file); other++)
		{
		}
		if (other < baked.tag_count)
			continue;
		profile_path(source, NULL, from, sizeof(from));
		if (tag->stored)
			copied = port_tag_store_copy(from, tag->file, folder, &stored);
		else
		{
			char source_path[MAXIMUM_PATH_LENGTH];
			FILE *stream;
			char *bytes = malloc(tag->file_size ? tag->file_size : 1);

			profile_path(source, tag->file, source_path, sizeof(source_path));
			profile_path(&baked, tag->file, path, sizeof(path));
			stream = fopen(source_path, "rb");
			copied = bytes && stream && fread(bytes, 1, tag->file_size, stream) == tag->file_size &&
				file_write(path, bytes, tag->file_size);
			if (stream)
				fclose(stream);
			free(bytes);
		}
		if (!copied)
		{
			platform_log("tag injector: %s cannot be baked into the map", tag->name);
			continue;
		}
		baked.tags[baked.tag_count] = *tag;
		baked.tags[baked.tag_count].enabled = 1;
		baked.tags[baked.tag_count].options[tag_option_index("failed")][0] = 0;
		profile_path(&baked, tag->file, path, sizeof(path));
		if (archive_entry_path(&entries[entry_count], tag->file, path))
			entry_count++;
		baked.tag_count++;
	}
	if (baked.tag_count)
	{
		char path[MAXIMUM_PATH_LENGTH];

		profile_path(&baked, "tags.pack", path, sizeof(path));
		entry_count += archive_entry_path(&entries[entry_count], "tags.pack", path);
		profile_path(&baked, "tags.index", path, sizeof(path));
		entry_count += archive_entry_path(&entries[entry_count], "tags.index", path);
		text = profile_text(&baked);
	}
	written = text != NULL;
	if (written)
	{
		memset(&entries[entry_count], 0, sizeof(entries[entry_count]));
		text_copy(entries[entry_count].name, sizeof(entries[entry_count].name), "profile.toml");
		entries[entry_count].bytes = text;
		entries[entry_count].size = (unsigned long)strlen(text);
		entry_count++;
		written = archive_write(entries, entry_count, archive);
	}
	index = baked.tag_count;
	free(text);
	free(entries);
	free(baked.tags);
	folder_delete(folder);
	return written ? index : 0;
}

long port_tag_profiles_baked_build(const long *profiles, const long *tags, long count, const char *archive)
{
	return baked_build(profiles, tags, count, archive, 0);
}

long port_tag_profiles_baked_build_local(const long *profiles, const long *tags, long count, const char *archive)
{
	return baked_build(profiles, tags, count, archive, 1);
}

/* the marker beside a share a client took a copy of (the copy's folder in
it), so that the copy is made once, however often it is played or deleted */
static void shared_imported_path(const char *id, char *path, size_t size)
{
	char name[SHARED_ID_LENGTH + sizeof(SHARED_IMPORTED_EXTENSION)];

	snprintf(name, sizeof(name), "%s%s", id, SHARED_IMPORTED_EXTENSION);
	port_tag_profiles_shared_path(name, path, (unsigned long)size);
}

long port_tag_profiles_shared_import(const char *id)
{
	char path[MAXIMUM_PATH_LENGTH];
	char name[MAXIMUM_NAME_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	struct posix_file_information information;
	long shared;
	long copy;

	if (!shared_id_valid(id) || !strcmp(id, "host") || !port_tag_profiles_shared_present(id))
		return -1;
	shared_imported_path(id, path, sizeof(path));
	if (posix_stat(path, &information) == 0)
		return -1;
	shared = port_tag_profiles_shared_open(id);
	if (shared < 0)
		return -1;
	snprintf(name, sizeof(name), "%s", port_tag_profiles.profiles[SHARED_PROFILE].name);
	copy = port_tag_profiles_duplicate(shared, name);
	port_tag_profiles_shared_close();
	if (copy < 0)
	{
		platform_log("tag injector: the shared profile %s cannot be copied into the profiles", id);
		return -1;
	}
	text_copy(folder, sizeof(folder), port_tag_profiles_folder(copy));
	/* (the host's multiplayer or campaign profile, playing the copy) */
	{
		char played[MAXIMUM_PATH_LENGTH];
		size_t length;

		char kept[MAXIMUM_PATH_LENGTH];
		char root_path[MAXIMUM_PATH_LENGTH];

		port_tag_profiles_shared_path(id, played, sizeof(played));
		length = strlen(played);
		profiles_root(root_path, sizeof(root_path));
		snprintf(played + length, sizeof(played) - length, "/%s", SHARED_MULTIPLAYER_FILE);
		if (posix_stat(played, &information) == 0)
		{
			port_tag_mp_profiles_import(played, SHARED_COPY_SUFFIX, folder);
			/* (and kept in the downloaded profile, which plays as the share) */
			snprintf(kept, sizeof(kept), "%s/%s/%s", root_path, folder, SHARED_MULTIPLAYER_FILE);
			file_copy(played, kept);
		}
		snprintf(played + length, sizeof(played) - length, "/%s", SHARED_CAMPAIGN_FILE);
		if (posix_stat(played, &information) == 0)
		{
			port_tag_campaign_profiles_import(played, SHARED_COPY_SUFFIX, folder);
			snprintf(kept, sizeof(kept), "%s/%s/%s", root_path, folder, SHARED_CAMPAIGN_FILE);
			file_copy(played, kept);
		}
	}
	if (!file_write(path, folder, (unsigned long)strlen(folder)))
		platform_log("tag injector: %s cannot be written: the share may be copied again", path);
	/* (the host's, not this install's: of the share, and of no owner known) */
	copy = port_tag_profiles_find(folder);
	if (copy >= 0)
	{
		char root[MAXIMUM_PATH_LENGTH];
		char copy_path[MAXIMUM_PATH_LENGTH];

		snprintf(copy_path, sizeof(copy_path), "%s/%s", profiles_root(root, sizeof(root)), folder);
		port_tag_meta_imported(&profile_get(copy)->meta, copy_path, id);
	}
	platform_log("tag injector: copied the shared profile %s into the profiles as %s", id, folder);
	return copy;
}

long port_tag_profiles_shared_import_all(void)
{
	char root[MAXIMUM_PATH_LENGTH];
	char name[256];
	void *directory;
	long imported = 0;

	shared_root(root, sizeof(root));
	directory = posix_directory_open(root);
	while (directory && posix_directory_next(directory, name, sizeof(name)))
	{
		char path[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;

		/* (the folders of the downloads: their hashes' digits) */
		snprintf(path, sizeof(path), "%s/%s", root, name);
		if (strlen(name) != 16 || strspn(name, "0123456789abcdef") != 16 || posix_stat(path, &information) != 0 ||
			!(information.flags & _posix_file_is_directory))
			continue;
		imported += port_tag_profiles_shared_import(name) >= 0;
	}
	if (directory)
		posix_directory_close(directory);
	return imported;
}

/* ---------- identity (port_tag_meta.h) */

/* a profile's folder's path */
static void profile_folder_path(const struct tag_profile *profile, char *path, size_t size)
{
	char root[MAXIMUM_PATH_LENGTH];

	snprintf(path, size, "%s/%s", profiles_root(root, sizeof(root)), profile->folder);
}

void port_tag_profiles_owner_set(const char *public_id, const char *private_code)
{
	long index;

	if (!public_id || !public_id[0] || !strcmp(port_tag_profiles.owner, public_id))
		return;
	text_copy(port_tag_profiles.owner, sizeof(port_tag_profiles.owner), public_id);
	for (index = 0; index < port_tag_profiles.profile_count; index++)
	{
		struct tag_profile *profile = &port_tag_profiles.profiles[index];
		char path[MAXIMUM_PATH_LENGTH];

		profile_folder_path(profile, path, sizeof(path));
		/* (the friend code an earlier build wrote: the account's public id) */
		port_tag_meta_owner_replace(&profile->meta, path, private_code, public_id);
		if (port_tag_meta_owner_fill(&profile->meta, path, public_id))
			platform_log("tag injector: the profile %s is %s's", profile->folder, public_id);
	}
}

static const struct port_tag_meta *profile_meta(long profile)
{
	const struct tag_profile *found = profile >= 0 && profile < port_tag_profiles.profile_count ?
		&port_tag_profiles.profiles[profile] : NULL;

	return found && found->meta.id[0] ? &found->meta : NULL;
}

const char *port_tag_profiles_id(long profile)
{
	return profile_meta(profile) ? profile_meta(profile)->id : "";
}

const char *port_tag_profiles_owner(long profile)
{
	return profile_meta(profile) ? profile_meta(profile)->owner : "";
}

long port_tag_profiles_revision(long profile)
{
	return profile_meta(profile) ? profile_meta(profile)->revision : 0;
}

const char *port_tag_profiles_origin(long profile)
{
	return profile_meta(profile) ? profile_meta(profile)->origin : "";
}

const char *port_tag_profiles_copied_from(long profile, long *revision)
{
	if (revision)
		*revision = profile_meta(profile) ? profile_meta(profile)->copied_revision : 0;
	return profile_meta(profile) ? profile_meta(profile)->copied_from : "";
}

int port_tag_profiles_author_count(long profile)
{
	return profile_meta(profile) ? profile_meta(profile)->author_count : 0;
}

const char *port_tag_profiles_author(long profile, int author)
{
	const struct port_tag_meta *meta = profile_meta(profile);

	return meta && author >= 0 && author < meta->author_count ? meta->authors[author] : "";
}

/* the meta's record of a profile's tag (NULL for none) */
static struct port_tag_meta_tag *profile_meta_tag(long profile, long tag)
{
	struct tag_profile *found = profile >= 0 && profile < port_tag_profiles.profile_count ?
		&port_tag_profiles.profiles[profile] : NULL;
	struct tag_profile_tag *entry = found && tag >= 0 && tag < found->tag_count ? &found->tags[tag] : NULL;

	return entry ? port_tag_meta_tag_find(&found->meta, entry->group, entry->name, entry->map) : NULL;
}

int port_tag_profiles_tag_fingerprint(long profile, long tag, char *digits, unsigned long size)
{
	struct port_tag_meta_tag *record = profile_meta_tag(profile, tag);
	crypto_blake2b_ctx context;
	unsigned char hash[PORT_TAG_META_FINGERPRINT_DIGITS / 2];
	unsigned long bundle_size = 0;
	unsigned long offset;
	long handle;
	int index;

	if (!digits || size <= PORT_TAG_META_FINGERPRINT_DIGITS || !record || !strcmp(record->source, "stock") ||
		port_tag_profiles_tag_is_stock(profile, tag))
	{
		if (digits && size)
			digits[0] = 0;
		return 0;
	}
	if (!record->data[0])
	{
		/* (its bundle's bytes as it is read back, however it is kept) */
		handle = port_tag_profiles_bundle_open(profile, tag, &bundle_size);
		if (handle < 0)
		{
			digits[0] = 0;
			return 0;
		}
		crypto_blake2b_init(&context, sizeof(hash));
		for (offset = 0; offset < bundle_size;)
		{
			unsigned char chunk[0x4000];
			unsigned long count = bundle_size - offset < sizeof(chunk) ? bundle_size - offset :
				(unsigned long)sizeof(chunk);

			if (!port_tag_profiles_bundle_read_at(handle, offset, chunk, count))
			{
				port_tag_profiles_bundle_close(handle);
				digits[0] = 0;
				return 0;
			}
			crypto_blake2b_update(&context, chunk, count);
			offset += count;
		}
		port_tag_profiles_bundle_close(handle);
		crypto_blake2b_final(&context, hash);
		for (index = 0; index < (int)sizeof(hash); index++)
			snprintf(record->data + 2 * index, 3, "%02x", hash[index]);
		{
			char path[MAXIMUM_PATH_LENGTH];

			profile_folder_path(&port_tag_profiles.profiles[profile], path, sizeof(path));
			port_tag_meta_write(&port_tag_profiles.profiles[profile].meta, path);
		}
	}
	text_copy(digits, size, record->data);
	return 1;
}

int port_tag_profiles_tag_fingerprint_seed(long profile, long tag, const char *digits)
{
	struct port_tag_meta_tag *record = profile_meta_tag(profile, tag);
	int index;

	if (!record || !digits || !port_tag_profiles_downloaded(profile) || !strcmp(record->source, "stock") ||
		port_tag_profiles_tag_is_stock(profile, tag) || strlen(digits) != PORT_TAG_META_FINGERPRINT_DIGITS)
	{
		return 0;
	}
	for (index = 0; index < PORT_TAG_META_FINGERPRINT_DIGITS; index++)
	{
		if (!isxdigit((unsigned char)digits[index]))
			return 0;
	}
	text_copy(record->data, sizeof(record->data), digits);
	return 1;
}

int port_tag_profiles_meta_save(long profile)
{
	char path[MAXIMUM_PATH_LENGTH];

	if (profile < 0 || profile >= port_tag_profiles.profile_count)
		return 0;
	profile_folder_path(&port_tag_profiles.profiles[profile], path, sizeof(path));
	return port_tag_meta_write(&port_tag_profiles.profiles[profile].meta, path);
}

int port_tag_profiles_tag_source_set(long profile, long tag, const char *source, const char *map_file,
	const char *map_version, const char *map_hash, const char *workshop, const char *match)
{
	struct port_tag_meta_tag *record = profile_meta_tag(profile, tag);
	char path[MAXIMUM_PATH_LENGTH];

	if (!record)
		return 0;
	text_copy(record->source, sizeof(record->source), source && source[0] ? source : "unknown");
	text_copy(record->map_file, sizeof(record->map_file), map_file);
	text_copy(record->map_version, sizeof(record->map_version), map_version);
	text_copy(record->map_hash, sizeof(record->map_hash), map_hash);
	text_copy(record->workshop, sizeof(record->workshop), workshop);
	text_copy(record->match, sizeof(record->match), match);
	profile_folder_path(&port_tag_profiles.profiles[profile], path, sizeof(path));
	return port_tag_meta_write(&port_tag_profiles.profiles[profile].meta, path);
}

const char *port_tag_profiles_tag_source(long profile, long tag, const char **map_file, const char **map_version)
{
	struct port_tag_meta_tag *record = profile_meta_tag(profile, tag);

	if (map_file)
		*map_file = record ? record->map_file : "";
	if (map_version)
		*map_version = record ? record->map_version : "";
	return record ? record->source : "";
}

const char *port_tag_profiles_tag_match(long profile, long tag)
{
	struct port_tag_meta_tag *record = profile_meta_tag(profile, tag);

	return record ? record->match : "";
}

/* ---------- downloaded profiles */

int port_tag_profiles_downloaded(long profile)
{
	const char *origin = port_tag_profiles_origin(profile);

	return !strcmp(origin, "imported") || !strcmp(origin, "downloaded");
}

int port_tag_profiles_unreliable(long profile)
{
	return profile_meta(profile) && profile_meta(profile)->unreliable;
}

void port_tag_profiles_downloaded_writes(int allowed)
{
	port_tag_profiles.downloaded_writes = allowed;
}

/* whether a profile is a downloaded one, kept as its owner has it: none of
its tags or settings changed here (but by its updates) */
static int profile_locked(long profile)
{
	if (!port_tag_profiles.downloaded_writes && port_tag_profiles_downloaded(profile))
	{
		platform_log("tag injector: %s is a downloaded profile: it stays as its owner made it (a copy of it can be "
			"changed)", port_tag_profiles_name(profile));
		return 1;
	}
	return 0;
}

/* ---------- share v2 (port/linux/game/tag_share2.c)

A network game's share told with its manifest: of each of its tags the
group, path and map and a fingerprint of its bundle, by which a client that
has a downloaded profile of the share's owner's id asks the host for the
tags it has not got alone (a delta: their bundles whole, and the share's
profile.toml and multiplayer or campaign profile), and makes its downloaded
profile the share in place. A downloaded profile of a share's id is that
share: the level plays it (port_tag_profiles_shared_open), and the share's
own folder can go. */

/* a bundle's fingerprint, of a file of a folder (a tag file's bundle as
port_tag_store.c reads it back, or a bundle as it is): as
port_tag_profiles_tag_fingerprint's */
static int folder_bundle_fingerprint(const char *folder_path, const char *file, char *digits)
{
	crypto_blake2b_ctx context;
	unsigned char hash[PORT_TAG_META_FINGERPRINT_DIGITS / 2];
	unsigned char chunk[0x4000];
	unsigned long size = 0;
	unsigned long offset;
	long handle = -1;
	FILE *stream = NULL;
	int index;
	int read = 1;

	digits[0] = 0;
	if (file_is_stored(file))
	{
		handle = port_tag_store_open(folder_path, file, &size);
		if (handle < 0)
			return 0;
	}
	else
	{
		char path[MAXIMUM_PATH_LENGTH];

		snprintf(path, sizeof(path), "%s/%s", folder_path, file);
		stream = fopen(path, "rb");
		if (!stream || fseek(stream, 0, SEEK_END) != 0 || ftell(stream) <= 0)
		{
			if (stream)
				fclose(stream);
			return 0;
		}
		size = (unsigned long)ftell(stream);
		fseek(stream, 0, SEEK_SET);
	}
	crypto_blake2b_init(&context, sizeof(hash));
	for (offset = 0; read && offset < size;)
	{
		unsigned long count = size - offset < sizeof(chunk) ? size - offset : (unsigned long)sizeof(chunk);

		read = handle >= 0 ? port_tag_store_read(handle, offset, chunk, count) :
			fread(chunk, 1, count, stream) == count;
		if (read)
			crypto_blake2b_update(&context, chunk, count);
		offset += count;
	}
	if (handle >= 0)
		port_tag_store_close(handle);
	if (stream)
		fclose(stream);
	if (!read)
		return 0;
	crypto_blake2b_final(&context, hash);
	for (index = 0; index < (int)sizeof(hash); index++)
		snprintf(digits + 2 * index, 3, "%02x", hash[index]);
	return 1;
}

/* a line's text kept to one line, without tabs */
static void manifest_clean(char *destination, size_t size, const char *source)
{
	size_t index;

	text_copy(destination, size, source);
	for (index = 0; destination[index]; index++)
	{
		if ((unsigned char)destination[index] < 0x20)
			destination[index] = ' ';
	}
}

long port_tag_profiles_share_manifest(const char *share_folder, const char *id, const char *owner, long revision,
	int unreliable, const char *const *authors, int author_count, char *text, unsigned long text_size)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	char folder_path[MAXIMUM_PATH_LENGTH];
	struct tag_profile shared;
	char clean[MAXIMUM_TAG_NAME_LENGTH];
	size_t length;
	long index;
	int author;

	if (!text || text_size < 512 || !shared_id_valid(share_folder))
		return -1;
	profiles_root(root, sizeof(root));
	snprintf(folder, sizeof(folder), "%s/%s", SHARED_FOLDER, share_folder);
	snprintf(folder_path, sizeof(folder_path), "%s/%s", root, folder);
	if (!profile_read(&shared, root, folder))
		return -1;
	manifest_clean(clean, sizeof(clean), shared.name);
	length = (size_t)snprintf(text, text_size, "OCEM 1\nid %s\nowner %s\nrevision %ld\nunreliable %d\nname %s\n",
		id ? id : "", owner ? owner : "", revision, unreliable ? 1 : 0, clean);
	for (author = 0; authors && author < author_count && length < text_size; author++)
		length += (size_t)snprintf(text + length, text_size - length, "author %s\n", authors[author]);
	for (index = 0; index < shared.tag_count && length < text_size; index++)
	{
		const struct tag_profile_tag *tag = &shared.tags[index];
		char group[5];
		char digits[PORT_TAG_META_FINGERPRINT_DIGITS + 1];
		char map[MAXIMUM_MAP_NAME_LENGTH];

		group_text(tag->group, group);
		if (tag->stock || !folder_bundle_fingerprint(folder_path, tag->file, digits))
			text_copy(digits, sizeof(digits), "-");
		manifest_clean(map, sizeof(map), tag->map);
		manifest_clean(clean, sizeof(clean), tag->name);
		length += (size_t)snprintf(text + length, text_size - length, "tag\t%s\t%s\t%lu\t%s\t%s\n", group, digits,
			tag->size, map, clean);
	}
	if (length < text_size)
		length += (size_t)snprintf(text + length, text_size - length, "end\n");
	profile_dispose(&shared);
	if (length >= text_size)
	{
		platform_log("tag injector: the share's manifest is longer than %lu bytes", text_size);
		return -1;
	}
	return (long)length;
}

long port_tag_profiles_share_delta_build(const char *share_folder, const long *tags, long count, const char *archive)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	char folder_path[MAXIMUM_PATH_LENGTH];
	char building[MAXIMUM_PATH_LENGTH];
	struct tag_profile shared;
	struct archive_entry *entries;
	unsigned char *bounce;
	long entry_count = 0;
	long bundles = 0;
	long index;
	int written = 1;

	if (!shared_id_valid(share_folder) || count < 0 || count > MAXIMUM_PROFILE_TAGS)
		return -1;
	profiles_root(root, sizeof(root));
	snprintf(folder, sizeof(folder), "%s/%s", SHARED_FOLDER, share_folder);
	snprintf(folder_path, sizeof(folder_path), "%s/%s", root, folder);
	if (!profile_read(&shared, root, folder))
		return -1;
	/* (its own buffer, not port_tag_profiles.bounce: tag_share2.c builds a
delta on a thread of its own) */
	entries = calloc((size_t)count + 4, sizeof(*entries));
	bounce = malloc(READ_BOUNCE_SIZE);
	if (!entries || !bounce)
	{
		free(entries);
		free(bounce);
		profile_dispose(&shared);
		return -1;
	}
	/* (its bundles whole, written out first: a tag file's pixels are in the
	pack, which a client has of its own) */
	port_tag_profiles_shared_path("deltabuild", building, sizeof(building));
	folder_delete(building);
	posix_make_directory(building);
	for (index = 0; written && index < count; index++)
	{
		long tag = tags[index];
		char name[32];
		char path[MAXIMUM_PATH_LENGTH];
		char digits[PORT_TAG_META_FINGERPRINT_DIGITS + 1];

		if (tag < 0 || tag >= shared.tag_count || shared.tags[tag].stock)
			continue;
		snprintf(name, sizeof(name), "%ld.tagbundle", tag);
		snprintf(path, sizeof(path), "%s/%s", building, name);
		if (file_is_stored(shared.tags[tag].file))
		{
			unsigned long size = 0;
			long handle = port_tag_store_open(folder_path, shared.tags[tag].file, &size);
			FILE *out = handle >= 0 ? fopen(path, "wb") : NULL;
			unsigned long offset;

			written = out != NULL;
			for (offset = 0; written && offset < size;)
			{
				unsigned long part = size - offset < READ_BOUNCE_SIZE ? size - offset :
					(unsigned long)READ_BOUNCE_SIZE;

				written = port_tag_store_read(handle, offset, bounce, part) && fwrite(bounce, 1, part, out) == part;
				offset += part;
			}
			if (out)
				written = fclose(out) == 0 && written;
			if (handle >= 0)
				port_tag_store_close(handle);
		}
		else
		{
			char from[MAXIMUM_PATH_LENGTH];

			snprintf(from, sizeof(from), "%s/%s", folder_path, shared.tags[tag].file);
			written = file_copy_through(from, path, bounce, READ_BOUNCE_SIZE);
		}
		(void)digits;
		if (written && archive_entry_path(&entries[entry_count], name, path))
		{
			entry_count++;
			bundles++;
		}
	}
	/* (its profile.toml, and the multiplayer or campaign profile it plays) */
	if (written)
	{
		char path[MAXIMUM_PATH_LENGTH];

		snprintf(path, sizeof(path), "%s/profile.toml", folder_path);
		written = archive_entry_path(&entries[entry_count++], "profile.toml", path);
		snprintf(path, sizeof(path), "%s/%s", folder_path, SHARED_MULTIPLAYER_FILE);
		entry_count += archive_entry_path(&entries[entry_count], SHARED_MULTIPLAYER_FILE, path);
		snprintf(path, sizeof(path), "%s/%s", folder_path, SHARED_CAMPAIGN_FILE);
		entry_count += archive_entry_path(&entries[entry_count], SHARED_CAMPAIGN_FILE, path);
	}
	written = written && archive_write_through(entries, entry_count, archive, bounce, READ_BOUNCE_SIZE);
	folder_delete(building);
	free(entries);
	free(bounce);
	profile_dispose(&shared);
	return written ? bundles : -1;
}

unsigned long long port_tag_profiles_share_delta_estimate(const char *share_folder, const long *tags, long count)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	char folder_path[MAXIMUM_PATH_LENGTH];
	struct tag_profile shared;
	unsigned long long total = 0;
	long index;

	if (!shared_id_valid(share_folder) || count < 0 || count > MAXIMUM_PROFILE_TAGS)
		return 0;
	profiles_root(root, sizeof(root));
	snprintf(folder, sizeof(folder), "%s/%s", SHARED_FOLDER, share_folder);
	snprintf(folder_path, sizeof(folder_path), "%s/%s", root, folder);
	if (!profile_read(&shared, root, folder))
		return 0;
	for (index = 0; index < count; index++)
	{
		long tag = tags[index];

		if (tag < 0 || tag >= shared.tag_count || shared.tags[tag].stock)
			continue;
		if (file_is_stored(shared.tags[tag].file))
		{
			/* (a tag file's header names its bundle's size: its regions are
			not read) */
			unsigned long size = 0;
			long handle = port_tag_store_open(folder_path, shared.tags[tag].file, &size);

			if (handle >= 0)
			{
				total += size;
				port_tag_store_close(handle);
			}
		}
		else
		{
			total += profile_file_size(&shared, shared.tags[tag].file);
		}
	}
	profile_dispose(&shared);
	return total;
}

/* the profiles' downloaded one of an owner's id, and of a share's (NONE) */
long port_tag_profiles_downloaded_find(const char *id)
{
	long index;

	for (index = 0; id && id[0] && index < port_tag_profiles.profile_count; index++)
	{
		if (port_tag_profiles_downloaded(index) && !strcmp(port_tag_profiles.profiles[index].meta.id, id))
			return index;
	}
	return -1;
}

static long downloaded_with_share(const char *share)
{
	long index;

	for (index = 0; share && share[0] && index < port_tag_profiles.profile_count; index++)
	{
		if (port_tag_profiles_downloaded(index) && !strcmp(port_tag_profiles.profiles[index].meta.share, share))
			return index;
	}
	return -1;
}

long port_tag_profiles_shared_downloaded(const char *id)
{
	return shared_id_valid(id) ? downloaded_with_share(id) : -1;
}

void port_tag_profiles_shared_folder_path(const char *id, char *path, unsigned long size)
{
	char own[MAXIMUM_PATH_LENGTH];
	struct posix_file_information information;
	long downloaded;

	port_tag_profiles_shared_path(id, own, sizeof(own));
	snprintf(path, (size_t)size, "%s", own);
	snprintf(own + strlen(own), sizeof(own) - strlen(own), "/profile.toml");
	if (posix_stat(own, &information) == 0)
		return;
	downloaded = downloaded_with_share(id);
	if (downloaded >= 0)
		profile_folder_path(&port_tag_profiles.profiles[downloaded], path, (size_t)size);
}

int port_tag_profiles_downloaded_identity(long profile, const char *id, const char *owner, const char *const *authors,
	int author_count, long revision, int unreliable, const char *share)
{
	char path[MAXIMUM_PATH_LENGTH];
	long index;

	if (profile < 0 || profile >= port_tag_profiles.profile_count)
		return 0;
	/* (never a profile of this machine's own: its owner has it) */
	for (index = 0; index < port_tag_profiles.profile_count; index++)
	{
		if (index != profile && !port_tag_profiles_downloaded(index) &&
			!strcmp(port_tag_profiles.profiles[index].meta.id, id ? id : ""))
		{
			platform_log("tag injector: the share's profile %s is this machine's own: its download is not kept as "
				"its owner's", id);
			return 0;
		}
	}
	profile_folder_path(&port_tag_profiles.profiles[profile], path, sizeof(path));
	return port_tag_meta_identity_set(&port_tag_profiles.profiles[profile].meta, path, id, owner, authors,
		author_count, revision, unreliable, share);
}

/* a delta's tag of a group, path and map (-1) */
static long profile_tag_of(const struct tag_profile *profile, unsigned long group, const char *name, const char *map)
{
	long index;

	for (index = 0; index < profile->tag_count; index++)
	{
		if (profile->tags[index].group == group && !names_compare(profile->tags[index].name, name) &&
			!strcmp(profile->tags[index].map, map))
			return index;
	}
	return -1;
}

int port_tag_profiles_downloaded_apply(long profile, const char *delta_id)
{
	char root[MAXIMUM_PATH_LENGTH];
	char folder[MAXIMUM_FOLDER_LENGTH];
	char delta_path[MAXIMUM_PATH_LENGTH];
	char target_path[MAXIMUM_PATH_LENGTH];
	struct tag_profile delta;
	struct tag_profile *found;
	long index;
	int applied = 1;
	static const char *const settings_files[] = { SHARED_MULTIPLAYER_FILE, SHARED_CAMPAIGN_FILE };
	size_t file;

	if (profile < 0 || profile >= port_tag_profiles.profile_count || !shared_id_valid(delta_id))
		return 0;
	profiles_root(root, sizeof(root));
	snprintf(folder, sizeof(folder), "%s/%s", SHARED_FOLDER, delta_id);
	snprintf(delta_path, sizeof(delta_path), "%s/%s", root, folder);
	if (!profile_read(&delta, root, folder))
		return 0;
	port_tag_profiles.downloaded_writes = 1;
	/* (its tags the share has not, taken out) */
	for (index = port_tag_profiles.profiles[profile].tag_count - 1; index >= 0; index--)
	{
		const struct tag_profile_tag *tag = &port_tag_profiles.profiles[profile].tags[index];

		if (profile_tag_of(&delta, tag->group, tag->name, tag->map) < 0)
			port_tag_profiles_tag_remove(profile, index);
	}
	/* (the share's tags it has not got, or of another bundle, added) */
	for (index = 0; applied && index < delta.tag_count; index++)
	{
		const struct tag_profile_tag *tag = &delta.tags[index];
		char bundle_path[MAXIMUM_PATH_LENGTH];
		FILE *stream;

		if (tag->stock)
		{
			if (port_tag_profiles_tag_find_from(profile, tag->group, tag->name, tag->map) < 0)
				applied = port_tag_profiles_tag_add_stock(profile, tag->group, tag->name) >= 0;
			continue;
		}
		snprintf(bundle_path, sizeof(bundle_path), "%s/%ld.tagbundle", delta_path, index);
		stream = fopen(bundle_path, "rb");
		if (!stream)
			continue;
		if (fseek(stream, 0, SEEK_END) == 0 && ftell(stream) > 0)
		{
			unsigned long size = (unsigned long)ftell(stream);
			unsigned char *bytes = malloc(size);

			fseek(stream, 0, SEEK_SET);
			applied = bytes && fread(bytes, 1, size, stream) == size &&
				port_tag_profiles_tag_add(profile, tag->map, tag->group, tag->name, bytes, size, size, NULL, 0);
			free(bytes);
		}
		fclose(stream);
	}
	/* (its settings and edits the share's, and its name) */
	found = &port_tag_profiles.profiles[profile];
	for (index = 0; applied && index < delta.tag_count; index++)
	{
		const struct tag_profile_tag *tag = &delta.tags[index];
		long target = port_tag_profiles_tag_find_from(profile, tag->group, tag->name, tag->map);
		struct tag_profile_tag *kept;

		if (target < 0)
			continue;
		kept = &found->tags[target];
		kept->enabled = tag->enabled;
		memcpy(kept->options, tag->options, sizeof(kept->options));
		free(kept->edits);
		kept->edits = NULL;
		kept->edit_count = 0;
		if (tag->edit_count)
		{
			kept->edits = malloc((size_t)tag->edit_count * sizeof(*kept->edits));
			if (kept->edits)
			{
				memcpy(kept->edits, tag->edits, (size_t)tag->edit_count * sizeof(*kept->edits));
				kept->edit_count = tag->edit_count;
			}
		}
	}
	if (applied)
	{
		text_copy(found->name, sizeof(found->name), delta.name);
		applied = profile_write(found);
	}
	/* (and the multiplayer or campaign profile it plays, the share's) */
	profile_folder_path(&port_tag_profiles.profiles[profile], target_path, sizeof(target_path));
	for (file = 0; applied && file < sizeof(settings_files) / sizeof(settings_files[0]); file++)
	{
		char from[MAXIMUM_PATH_LENGTH];
		char to[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;

		snprintf(from, sizeof(from), "%s/%s", delta_path, settings_files[file]);
		snprintf(to, sizeof(to), "%s/%s", target_path, settings_files[file]);
		if (posix_stat(from, &information) == 0)
			applied = file_copy(from, to);
		else
			remove(to);
	}
	port_tag_profiles.downloaded_writes = 0;
	profile_dispose(&delta);
	platform_log("tag injector: the downloaded profile %s %s the share's", port_tag_profiles_name(profile),
		applied ? "is made" : "could not be made");
	return applied;
}

long port_tag_profiles_shared_prune(void)
{
	char root[MAXIMUM_PATH_LENGTH];
	char name[256];
	void *directory;
	long pruned = 0;

	shared_root(root, sizeof(root));
	directory = posix_directory_open(root);
	while (directory && posix_directory_next(directory, name, sizeof(name)))
	{
		char path[MAXIMUM_PATH_LENGTH];
		char target[MAXIMUM_PATH_LENGTH];
		struct posix_file_information information;
		long downloaded;
		size_t file;
		static const char *const settings_files[] = { SHARED_MULTIPLAYER_FILE, SHARED_CAMPAIGN_FILE };

		snprintf(path, sizeof(path), "%s/%s", root, name);
		if (strlen(name) != 16 || strspn(name, "0123456789abcdef") != 16 || posix_stat(path, &information) != 0 ||
			!(information.flags & _posix_file_is_directory))
			continue;
		downloaded = downloaded_with_share(name);
		if (downloaded < 0)
			continue;
		/* (its multiplayer or campaign profile kept with the downloaded one,
		which an earlier build's copy left out) */
		profile_folder_path(&port_tag_profiles.profiles[downloaded], target, sizeof(target));
		for (file = 0; file < sizeof(settings_files) / sizeof(settings_files[0]); file++)
		{
			char from[MAXIMUM_PATH_LENGTH];
			char to[MAXIMUM_PATH_LENGTH];

			snprintf(from, sizeof(from), "%s/%s", path, settings_files[file]);
			snprintf(to, sizeof(to), "%s/%s", target, settings_files[file]);
			if (posix_stat(from, &information) == 0 && posix_stat(to, &information) != 0)
				file_copy(from, to);
		}
		if (port_tag_profiles.shared_open &&
			!strcmp(port_tag_profiles.profiles[SHARED_PROFILE].folder + strlen(SHARED_FOLDER) + 1, name))
			port_tag_profiles_shared_close();
		folder_delete(path);
		snprintf(path, sizeof(path), "%s/%s.tagshare", root, name);
		remove(path);
		pruned++;
	}
	if (directory)
		posix_directory_close(directory);
	if (pruned)
		platform_log("tag injector: %ld shares are their downloaded profiles now: their own folders are let go",
			pruned);
	return pruned;
}

/* ---------- publishing (port/linux/game/tag_publish.c) */

static int profile_meta_write(long profile)
{
	char path[MAXIMUM_PATH_LENGTH];

	if (profile < 0 || profile >= port_tag_profiles.profile_count || !port_tag_profiles.profiles[profile].meta.id[0])
		return 0;
	profile_folder_path(&port_tag_profiles.profiles[profile], path, sizeof(path));
	return port_tag_meta_write(&port_tag_profiles.profiles[profile].meta, path);
}

const char *port_tag_profiles_published(long profile, long *revision)
{
	if (revision)
		*revision = profile_meta(profile) ? profile_meta(profile)->published_revision : 0;
	return profile_meta(profile) ? profile_meta(profile)->published : "";
}

int port_tag_profiles_published_set(long profile, const char *visibility, long revision)
{
	if (!profile_meta(profile))
		return 0;
	text_copy(port_tag_profiles.profiles[profile].meta.published, sizeof(port_tag_profiles.profiles[profile].meta.published),
		visibility);
	port_tag_profiles.profiles[profile].meta.published_revision = revision;
	return profile_meta_write(profile);
}

int port_tag_profiles_boosted(long profile)
{
	return profile_meta(profile) && profile_meta(profile)->boosted;
}

int port_tag_profiles_boosted_set(long profile, int boosted)
{
	if (!profile_meta(profile))
		return 0;
	port_tag_profiles.profiles[profile].meta.boosted = boosted != 0;
	return profile_meta_write(profile);
}

long port_tag_profiles_update_revision(long profile)
{
	const struct port_tag_meta *meta = profile_meta(profile);

	return meta && meta->update_revision > meta->revision ? meta->update_revision : 0;
}

int port_tag_profiles_update_revision_set(long profile, long revision)
{
	if (!profile_meta(profile) || port_tag_profiles.profiles[profile].meta.update_revision == revision)
		return 0;
	port_tag_profiles.profiles[profile].meta.update_revision = revision;
	return profile_meta_write(profile);
}

int port_tag_profiles_revision_raise(long profile, long revision)
{
	if (!profile_meta(profile) || port_tag_profiles.profiles[profile].meta.revision >= revision)
		return 0;
	port_tag_profiles.profiles[profile].meta.revision = revision;
	return profile_meta_write(profile);
}

const char *port_tag_profiles_tag_source_more(long profile, long tag, const char **map_hash, const char **workshop)
{
	struct port_tag_meta_tag *record = profile_meta_tag(profile, tag);

	if (map_hash)
		*map_hash = record ? record->map_hash : "";
	if (workshop)
		*workshop = record ? record->workshop : "";
	return record ? record->match : "";
}

/* ---------- made again from its maps (port/linux/game/tag_rebuild.c) */

const char *port_tag_profiles_owner_id(void)
{
	return port_tag_profiles.owner;
}

int port_tag_profiles_identity_adopt(long profile, const char *id, long revision, const char *published)
{
	struct port_tag_meta *meta;
	long index;

	if (profile < 0 || profile >= port_tag_profiles.profile_count || !id || strlen(id) != PORT_TAG_META_ID_DIGITS)
		return 0;
	for (index = 0; index < port_tag_profiles.profile_count; index++)
	{
		if (index != profile && !strcmp(port_tag_profiles.profiles[index].meta.id, id))
			return 0;
	}
	meta = &port_tag_profiles.profiles[profile].meta;
	text_copy(meta->id, sizeof(meta->id), id);
	meta->revision = revision > 0 ? revision : 1;
	/* (published already, at that revision: it is the server's. Or, made
	here without some of its tags (published ""), not published from here:
	never sent over the server's whole one, nor withdrawn) */
	text_copy(meta->published, sizeof(meta->published), published ? published : "");
	meta->published_revision = published && published[0] ? meta->revision : 0;
	return profile_meta_write(profile);
}
