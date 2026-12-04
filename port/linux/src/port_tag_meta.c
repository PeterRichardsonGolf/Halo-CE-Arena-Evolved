/*
PORT_TAG_META.C

A Tag Injector profile's identity, beside its profile.toml
(port_tag_meta.h).
*/

#include "platform.h"
#include "port_config.h"
#include "port_tag_meta.h"
#include "port_tag_profiles.h"
#include "posix.h"
#include "tomlc17.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- constants */

/* the most of a meta file read, and written */
#define META_MAXIMUM_SIZE (1024UL * 1024)
#define META_PATH_LENGTH 1024

/* ---------- private code */

static void meta_copy(char *destination, size_t size, const char *source)
{
	snprintf(destination, size, "%s", source ? source : "");
}

static unsigned long meta_now(void)
{
	time_t now = time(NULL);

	return now > 0 ? (unsigned long)now : 0;
}

static void meta_group_text(unsigned long group, char text[5])
{
	int index;

	for (index = 0; index < 4; index++)
	{
		char character = (char)(group >> (24 - 8 * index));

		text[index] = character >= 0x20 && character < 0x7F ? character : '?';
	}
	text[4] = 0;
}

static int meta_group_parse(const char *text, unsigned long *group)
{
	size_t length = text ? strlen(text) : 0;
	size_t index;

	if (!length || length > 4)
		return 0;
	*group = 0;
	for (index = 0; index < 4; index++)
		*group = *group << 8 | (unsigned char)(index < length ? text[index] : ' ');
	return 1;
}

/* whether text is hex digits alone, of a length (0: any) */
static int meta_digits(const char *text, size_t length)
{
	size_t index;

	if (!text || (length && strlen(text) != length))
		return 0;
	for (index = 0; text[index]; index++)
	{
		if (!((text[index] >= '0' && text[index] <= '9') || (text[index] >= 'a' && text[index] <= 'f')))
			return 0;
	}
	return 1;
}

static const char *meta_text(toml_datum_t table, const char *key)
{
	toml_datum_t value = toml_get(table, key);

	return value.type == TOML_STRING ? value.u.s : NULL;
}

static long long meta_integer(toml_datum_t table, const char *key, long long otherwise)
{
	toml_datum_t value = toml_get(table, key);

	return value.type == TOML_INT64 ? value.u.int64 : otherwise;
}

/* a string's characters, escaped as TOML reads them back, after what text
holds; 0 when there is no room */
static int meta_append_string(char **text, size_t *length, size_t *capacity, const char *value)
{
	for (; value && *value; value++)
	{
		unsigned char character = (unsigned char)*value;
		char escaped[8];
		size_t count;

		if (character < 0x20 || character == 0x7F)
			count = (size_t)snprintf(escaped, sizeof(escaped), "\\u%04X", character);
		else if (character == '"' || character == '\\')
		{
			escaped[0] = '\\';
			escaped[1] = (char)character;
			count = 2;
		}
		else
		{
			escaped[0] = (char)character;
			count = 1;
		}
		if (*length + count + 1 > *capacity)
		{
			size_t grown = *capacity * 2 + count + 256;
			char *larger;

			if (grown > META_MAXIMUM_SIZE || !(larger = realloc(*text, grown)))
				return 0;
			*text = larger;
			*capacity = grown;
		}
		memcpy(*text + *length, escaped, count);
		*length += count;
		(*text)[*length] = 0;
	}
	return 1;
}

static int meta_append(char **text, size_t *length, size_t *capacity, const char *format_text)
{
	size_t count = strlen(format_text);

	if (*length + count + 1 > *capacity)
	{
		size_t grown = *capacity * 2 + count + 256;
		char *larger;

		if (grown > META_MAXIMUM_SIZE || !(larger = realloc(*text, grown)))
			return 0;
		*text = larger;
		*capacity = grown;
	}
	memcpy(*text + *length, format_text, count + 1);
	*length += count;
	return 1;
}

/* key = "value" and a line */
static int meta_append_pair(char **text, size_t *length, size_t *capacity, const char *key, const char *value)
{
	return meta_append(text, length, capacity, key) && meta_append(text, length, capacity, " = \"") &&
		meta_append_string(text, length, capacity, value) && meta_append(text, length, capacity, "\"\n");
}

static int meta_append_number(char **text, size_t *length, size_t *capacity, const char *key, unsigned long value)
{
	char line[96];

	snprintf(line, sizeof(line), "%s = %lu\n", key, value);
	return meta_append(text, length, capacity, line);
}

static int meta_author_add(struct port_tag_meta *meta, const char *code)
{
	int index;

	if (!code || !code[0])
		return 0;
	for (index = 0; index < meta->author_count; index++)
	{
		if (!strcmp(meta->authors[index], code))
			return 0;
	}
	if (meta->author_count == PORT_TAG_META_MAXIMUM_AUTHORS)
		return 0;
	meta_copy(meta->authors[meta->author_count++], sizeof(meta->authors[0]), code);
	return 1;
}

/* reads the folder's meta: 0 when it has none this build reads */
static int meta_read(struct port_tag_meta *meta, const char *folder_path)
{
	char path[META_PATH_LENGTH];
	size_t size = 0;
	char *text;
	toml_result_t result;
	toml_datum_t value;
	toml_datum_t tags;
	const char *id;
	int index;

	memset(meta, 0, sizeof(*meta));
	snprintf(path, sizeof(path), "%s/%s", folder_path, PORT_TAG_META_FILE);
	text = config_file_read(path, &size);
	if (!text)
		return 0;
	if (size > META_MAXIMUM_SIZE)
	{
		free(text);
		platform_log("tag injector: %s is too large to be a profile's meta: the profile is given another", path);
		return 0;
	}
	result = toml_parse(text, (int)size);
	free(text);
	if (!result.ok)
	{
		platform_log("tag injector: %s cannot be read: the profile is given another", path);
		toml_free(result);
		return 0;
	}
	id = meta_text(result.toptab, "id");
	if (meta_integer(result.toptab, "meta", 0) < 1 || !meta_digits(id, PORT_TAG_META_ID_DIGITS))
	{
		platform_log("tag injector: %s is not a profile's meta: the profile is given another", path);
		toml_free(result);
		return 0;
	}
	meta_copy(meta->id, sizeof(meta->id), id);
	meta_copy(meta->folder, sizeof(meta->folder), meta_text(result.toptab, "folder"));
	meta_copy(meta->owner, sizeof(meta->owner), meta_text(result.toptab, "owner"));
	meta_copy(meta->origin, sizeof(meta->origin), meta_text(result.toptab, "origin"));
	if (!meta->origin[0])
		meta_copy(meta->origin, sizeof(meta->origin), "local");
	meta_copy(meta->copied_from, sizeof(meta->copied_from), meta_text(result.toptab, "copied_from"));
	meta->copied_revision = (long)meta_integer(result.toptab, "copied_revision", 0);
	meta_copy(meta->share, sizeof(meta->share), meta_text(result.toptab, "share"));
	meta->revision = (long)meta_integer(result.toptab, "revision", 1);
	{
		toml_datum_t unreliable = toml_get(result.toptab, "unreliable");

		meta->unreliable = unreliable.type == TOML_BOOLEAN && unreliable.u.boolean;
	}
	meta_copy(meta->published, sizeof(meta->published), meta_text(result.toptab, "published"));
	meta->published_revision = (long)meta_integer(result.toptab, "published_revision", 0);
	meta->update_revision = (long)meta_integer(result.toptab, "update_revision", 0);
	{
		toml_datum_t boosted = toml_get(result.toptab, "boosted");

		meta->boosted = boosted.type == TOML_BOOLEAN && boosted.u.boolean;
	}
	/* (an old format share's, whatever its file says) */
	if (!strcmp(meta->origin, "imported"))
		meta->unreliable = 1;
	if (meta->revision < 1)
		meta->revision = 1;
	meta->created = (unsigned long)meta_integer(result.toptab, "created", 0);
	meta->modified = (unsigned long)meta_integer(result.toptab, "modified", 0);
	value = toml_get(result.toptab, "authors");
	for (index = 0; value.type == TOML_ARRAY && index < value.u.arr.size; index++)
	{
		if (value.u.arr.elem[index].type == TOML_STRING)
			meta_author_add(meta, value.u.arr.elem[index].u.s);
	}
	tags = toml_get(result.toptab, "tags");
	if (tags.type == TOML_ARRAY && tags.u.arr.size > 0)
		meta->tags = calloc((size_t)tags.u.arr.size, sizeof(*meta->tags));
	for (index = 0; meta->tags && index < tags.u.arr.size; index++)
	{
		toml_datum_t entry = tags.u.arr.elem[index];
		struct port_tag_meta_tag *tag = &meta->tags[meta->tag_count];
		const char *name;
		const char *data;

		if (entry.type != TOML_TABLE)
			continue;
		name = meta_text(entry, "tag");
		if (!meta_group_parse(meta_text(entry, "group"), &tag->group) || !name || strlen(name) >= sizeof(tag->name))
			continue;
		meta_copy(tag->name, sizeof(tag->name), name);
		meta_copy(tag->map, sizeof(tag->map), meta_text(entry, "map"));
		data = meta_text(entry, "data");
		meta_copy(tag->data, sizeof(tag->data), meta_digits(data, PORT_TAG_META_FINGERPRINT_DIGITS) ? data : "");
		tag->file_size = (unsigned long)meta_integer(entry, "file_size", 0);
		tag->file_time = (unsigned long)meta_integer(entry, "file_time", 0);
		tag->settings = (unsigned long)meta_integer(entry, "settings", 0);
		meta_copy(tag->source, sizeof(tag->source), meta_text(entry, "source"));
		if (!tag->source[0])
			meta_copy(tag->source, sizeof(tag->source), "unknown");
		meta_copy(tag->map_file, sizeof(tag->map_file), meta_text(entry, "map_file"));
		meta_copy(tag->map_version, sizeof(tag->map_version), meta_text(entry, "map_version"));
		meta_copy(tag->map_hash, sizeof(tag->map_hash), meta_text(entry, "map_hash"));
		meta_copy(tag->workshop, sizeof(tag->workshop), meta_text(entry, "workshop"));
		meta_copy(tag->match, sizeof(tag->match), meta_text(entry, "match"));
		meta->tag_count++;
	}
	toml_free(result);
	return 1;
}

/* ---------- public code */

void port_tag_meta_random_digits(char *digits, int count)
{
	unsigned char bytes[32];
	int index;

	if (count > (int)sizeof(bytes))
		count = (int)sizeof(bytes);
	posix_random_bytes(bytes, (posix_ulong)count);
	for (index = 0; index < count; index++)
		snprintf(digits + 2 * index, 3, "%02x", bytes[index]);
	digits[2 * count] = 0;
}

struct port_tag_meta_tag *port_tag_meta_tag_find(struct port_tag_meta *meta, unsigned long group, const char *name,
	const char *map)
{
	long index;

	for (index = 0; meta && index < meta->tag_count; index++)
	{
		struct port_tag_meta_tag *tag = &meta->tags[index];

		if (tag->group == group && !strcmp(tag->name, name ? name : "") && !strcmp(tag->map, map ? map : ""))
			return tag;
	}
	return NULL;
}

int port_tag_meta_write(const struct port_tag_meta *meta, const char *folder_path)
{
	char path[META_PATH_LENGTH];
	size_t length = 0;
	size_t capacity = 4096;
	char *text = malloc(capacity);
	int written = text != NULL;
	long index;
	int author;

	if (text)
		text[0] = 0;
	written = written &&
		meta_append(&text, &length, &capacity,
			"# the Tag Injector's profile's identity: who made it, its revision, and where its tags came from\n"
			"# (profile.toml is the profile: this is read beside it, and written by the game)\n") &&
		meta_append_number(&text, &length, &capacity, "meta", PORT_TAG_META_FORMAT) &&
		meta_append_pair(&text, &length, &capacity, "id", meta->id) &&
		meta_append_pair(&text, &length, &capacity, "folder", meta->folder) &&
		meta_append_pair(&text, &length, &capacity, "owner", meta->owner) &&
		meta_append(&text, &length, &capacity, "authors = [");
	for (author = 0; written && author < meta->author_count; author++)
	{
		written = meta_append(&text, &length, &capacity, author ? ", \"" : "\"") &&
			meta_append_string(&text, &length, &capacity, meta->authors[author]) &&
			meta_append(&text, &length, &capacity, "\"");
	}
	written = written && meta_append(&text, &length, &capacity, "]\n") &&
		meta_append_pair(&text, &length, &capacity, "origin", meta->origin);
	if (written && meta->copied_from[0])
	{
		written = meta_append_pair(&text, &length, &capacity, "copied_from", meta->copied_from) &&
			meta_append_number(&text, &length, &capacity, "copied_revision", (unsigned long)meta->copied_revision);
	}
	if (written && meta->share[0])
		written = meta_append_pair(&text, &length, &capacity, "share", meta->share);
	if (written && meta->unreliable)
		written = meta_append(&text, &length, &capacity, "unreliable = true\n");
	if (written && meta->published[0])
	{
		written = meta_append_pair(&text, &length, &capacity, "published", meta->published) &&
			meta_append_number(&text, &length, &capacity, "published_revision", (unsigned long)meta->published_revision);
	}
	if (written && meta->boosted)
		written = meta_append(&text, &length, &capacity, "boosted = true\n");
	if (written && meta->update_revision)
		written = meta_append_number(&text, &length, &capacity, "update_revision", (unsigned long)meta->update_revision);
	written = written && meta_append_number(&text, &length, &capacity, "revision", (unsigned long)meta->revision) &&
		meta_append_number(&text, &length, &capacity, "created", meta->created) &&
		meta_append_number(&text, &length, &capacity, "modified", meta->modified);
	for (index = 0; written && index < meta->tag_count; index++)
	{
		const struct port_tag_meta_tag *tag = &meta->tags[index];
		char group[5];

		meta_group_text(tag->group, group);
		written = meta_append(&text, &length, &capacity, "\n[[tags]]\n") &&
			meta_append_pair(&text, &length, &capacity, "group", group) &&
			meta_append_pair(&text, &length, &capacity, "tag", tag->name) &&
			meta_append_pair(&text, &length, &capacity, "map", tag->map) &&
			meta_append_pair(&text, &length, &capacity, "data", tag->data) &&
			meta_append_number(&text, &length, &capacity, "file_size", tag->file_size) &&
			meta_append_number(&text, &length, &capacity, "file_time", tag->file_time) &&
			meta_append_number(&text, &length, &capacity, "settings", tag->settings) &&
			meta_append_pair(&text, &length, &capacity, "source", tag->source) &&
			meta_append_pair(&text, &length, &capacity, "map_file", tag->map_file) &&
			meta_append_pair(&text, &length, &capacity, "map_version", tag->map_version) &&
			meta_append_pair(&text, &length, &capacity, "map_hash", tag->map_hash) &&
			meta_append_pair(&text, &length, &capacity, "workshop", tag->workshop) &&
			meta_append_pair(&text, &length, &capacity, "match", tag->match);
	}
	snprintf(path, sizeof(path), "%s/%s", folder_path, PORT_TAG_META_FILE);
	written = written && port_tag_profiles_file_write(path, text, (unsigned long)length);
	if (!written)
		platform_log("tag injector: %s cannot be written", path);
	free(text);
	return written;
}

void port_tag_meta_dispose(struct port_tag_meta *meta)
{
	if (!meta)
		return;
	free(meta->tags);
	memset(meta, 0, sizeof(*meta));
}

int port_tag_meta_sync(struct port_tag_meta *meta, const char *folder_path, const char *folder,
	const struct port_tag_meta_seen *seen, long seen_count, const char *owner, const char *imported_share)
{
	struct port_tag_meta_tag *tags = seen_count > 0 ? calloc((size_t)seen_count, sizeof(*tags)) : NULL;
	int made;
	int changed;
	int content_changed = 0;
	long index;

	/* (what it held before: the file is what is known) */
	port_tag_meta_dispose(meta);
	made = !meta_read(meta, folder_path);
	changed = made;

	if (seen_count > 0 && !tags)
	{
		port_tag_meta_dispose(meta);
		return 0;
	}
	if (made)
	{
		/* (a profile this build has not seen: a build before it made it, or
		it came in a folder from elsewhere) */
		port_tag_meta_random_digits(meta->id, PORT_TAG_META_ID_DIGITS / 2);
		meta_copy(meta->origin, sizeof(meta->origin), imported_share && imported_share[0] ? "imported" : "local");
		meta_copy(meta->share, sizeof(meta->share), imported_share);
		meta->unreliable = imported_share && imported_share[0];
		meta->revision = 1;
		meta->created = meta_now();
		meta->modified = meta->created;
	}
	meta->moved = !made && strcmp(meta->folder, folder);
	if (strcmp(meta->folder, folder))
	{
		meta_copy(meta->folder, sizeof(meta->folder), folder);
		changed = 1;
	}
	/* (a profile made here: its owner, once this install's account is known) */
	if (!meta->owner[0] && owner && owner[0] && !strcmp(meta->origin, "local"))
	{
		meta_copy(meta->owner, sizeof(meta->owner), owner);
		meta_author_add(meta, owner);
		changed = 1;
	}
	/* (its tags as the profile has them now, each with what was known of it) */
	for (index = 0; index < seen_count; index++)
	{
		struct port_tag_meta_tag *known = port_tag_meta_tag_find(meta, seen[index].group, seen[index].name,
			seen[index].map);
		struct port_tag_meta_tag *tag = &tags[index];

		if (known)
			*tag = *known;
		else
		{
			tag->group = seen[index].group;
			meta_copy(tag->name, sizeof(tag->name), seen[index].name);
			meta_copy(tag->map, sizeof(tag->map), seen[index].map);
			meta_copy(tag->source, sizeof(tag->source), seen[index].stock ? "stock" : "unknown");
			tag->file_size = seen[index].file_size;
			tag->file_time = seen[index].file_time;
			tag->settings = seen[index].settings;
			content_changed = 1;
			continue;
		}
		if (tag->file_size != seen[index].file_size || tag->file_time != seen[index].file_time)
		{
			/* (its bundle was written again: its fingerprint is taken anew
			when wanted) */
			tag->data[0] = 0;
			tag->file_size = seen[index].file_size;
			tag->file_time = seen[index].file_time;
			content_changed = 1;
		}
		if (tag->settings != seen[index].settings)
		{
			tag->settings = seen[index].settings;
			content_changed = 1;
		}
	}
	if (seen_count != meta->tag_count)
		content_changed = 1;
	free(meta->tags);
	meta->tags = tags;
	meta->tag_count = seen_count;
	if (content_changed && !made)
	{
		meta->revision++;
		meta->modified = meta_now();
	}
	if (changed || content_changed)
	{
		if (made)
			platform_log("tag injector: the profile %s is given its identity (%s)", folder, meta->id);
		port_tag_meta_write(meta, folder_path);
	}
	return 1;
}

int port_tag_meta_owner_fill(struct port_tag_meta *meta, const char *folder_path, const char *owner)
{
	if (meta->owner[0] || !owner || !owner[0] || strcmp(meta->origin, "local") || !meta->id[0])
		return 0;
	meta_copy(meta->owner, sizeof(meta->owner), owner);
	meta_author_add(meta, owner);
	return port_tag_meta_write(meta, folder_path);
}

int port_tag_meta_owner_replace(struct port_tag_meta *meta, const char *folder_path, const char *from, const char *to)
{
	int changed = 0;
	int author;

	if (!from || !from[0] || !to || !to[0])
		return 0;
	if (!strcmp(meta->owner, from))
	{
		meta_copy(meta->owner, sizeof(meta->owner), to);
		changed = 1;
	}
	for (author = 0; author < meta->author_count; author++)
	{
		if (!strcmp(meta->authors[author], from))
		{
			meta_copy(meta->authors[author], sizeof(meta->authors[0]), to);
			changed = 1;
		}
	}
	return changed && port_tag_meta_write(meta, folder_path);
}

int port_tag_meta_identity_set(struct port_tag_meta *meta, const char *folder_path, const char *id,
	const char *owner, const char *const *authors, int author_count, long revision, int unreliable, const char *share)
{
	int author;

	if (!id || strlen(id) != PORT_TAG_META_ID_DIGITS || !meta_digits(id, PORT_TAG_META_ID_DIGITS))
		return 0;
	meta_copy(meta->id, sizeof(meta->id), id);
	meta_copy(meta->origin, sizeof(meta->origin), "downloaded");
	meta_copy(meta->owner, sizeof(meta->owner), owner);
	meta->author_count = 0;
	for (author = 0; authors && author < author_count; author++)
		meta_author_add(meta, authors[author]);
	if (!meta->author_count)
		meta_author_add(meta, owner);
	meta->copied_from[0] = 0;
	meta->copied_revision = 0;
	meta_copy(meta->share, sizeof(meta->share), share);
	meta->revision = revision > 0 ? revision : 1;
	meta->unreliable = unreliable != 0;
	meta->modified = meta_now();
	return port_tag_meta_write(meta, folder_path);
}

int port_tag_meta_imported(struct port_tag_meta *meta, const char *folder_path, const char *share)
{
	meta_copy(meta->origin, sizeof(meta->origin), "imported");
	meta_copy(meta->share, sizeof(meta->share), share);
	meta->unreliable = 1;
	meta->owner[0] = 0;
	meta->author_count = 0;
	return port_tag_meta_write(meta, folder_path);
}

int port_tag_meta_copied(struct port_tag_meta *meta, const char *folder_path,
	const struct port_tag_meta *original, const char *owner)
{
	int author;

	port_tag_meta_random_digits(meta->id, PORT_TAG_META_ID_DIGITS / 2);
	meta_copy(meta->origin, sizeof(meta->origin), "copy");
	meta_copy(meta->copied_from, sizeof(meta->copied_from), original->id);
	meta->copied_revision = original->revision;
	meta->share[0] = 0;
	meta->published[0] = 0;
	meta->published_revision = 0;
	meta->boosted = 0;
	meta->update_revision = 0;
	/* (an old format share's copy, and its copies, stay unreliable) */
	meta->unreliable = original->unreliable || !strcmp(original->origin, "imported");
	/* (everyone whose it was, then the copy's owner) */
	meta->author_count = 0;
	for (author = 0; author < original->author_count; author++)
		meta_author_add(meta, original->authors[author]);
	if (!original->author_count)
		meta_author_add(meta, original->owner);
	meta_copy(meta->owner, sizeof(meta->owner), owner);
	meta_author_add(meta, owner);
	meta->revision = 1;
	meta->created = meta_now();
	meta->modified = meta->created;
	return port_tag_meta_write(meta, folder_path);
}

int port_tag_meta_split(struct port_tag_meta *meta, const char *folder_path)
{
	char original[PORT_TAG_META_ID_DIGITS + 1];

	meta_copy(original, sizeof(original), meta->id);
	port_tag_meta_random_digits(meta->id, PORT_TAG_META_ID_DIGITS / 2);
	meta_copy(meta->origin, sizeof(meta->origin), "copy");
	meta_copy(meta->copied_from, sizeof(meta->copied_from), original);
	meta->copied_revision = meta->revision;
	meta->revision = 1;
	meta->created = meta_now();
	meta->modified = meta->created;
	platform_log("tag injector: the profile %s was copied with %s's identity: it is given its own (%s)",
		meta->folder, original, meta->id);
	return port_tag_meta_write(meta, folder_path);
}
