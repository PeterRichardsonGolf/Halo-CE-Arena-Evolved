/*
AE_MAC_FOLDER.C

See ae_mac_folder.h.
*/

#include "ae_mac_folder.h"
#include "ae_mac_folder_rules.h"
#include "platform.h"
#include "posix.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COPY_MAX_DEPTH 8

static int is_directory(const char *path)
{
	struct posix_file_information information;

	return posix_stat(path, &information) == 0 && (information.flags & _posix_file_is_directory);
}

static int exists(const char *path)
{
	struct posix_file_information information;

	return posix_stat(path, &information) == 0;
}

/* the file's text, up to 1 MB (a config.toml); NULL when unreadable */
static char *read_text(const char *path)
{
	FILE *file = fopen(path, "rb");
	char *text;
	size_t count;

	if (!file)
		return NULL;
	text = (char *)malloc(1024 * 1024 + 1);
	if (!text)
	{
		fclose(file);
		return NULL;
	}
	count = fread(text, 1, 1024 * 1024, file);
	fclose(file);
	text[count] = 0;
	return text;
}

/* one file copied to <destination>.new, then put in place; a file already there is the player's and stays */
static int copy_file(const char *source, const char *destination)
{
	char temporary[1100];
	char buffer[16384];
	FILE *from, *to;
	size_t count;
	int good = 1;

	if (exists(destination) || snprintf(temporary, sizeof(temporary), "%s.new", destination) >= (int)sizeof(temporary))
		return 0;
	if (!(from = fopen(source, "rb")))
		return 0;
	if (!(to = fopen(temporary, "wb")))
	{
		fclose(from);
		return 0;
	}
	while ((count = fread(buffer, 1, sizeof(buffer), from)) > 0)
	{
		if (fwrite(buffer, 1, count, to) != count)
		{
			good = 0;
			break;
		}
	}
	if (ferror(from))
		good = 0;
	fclose(from);
	if (fclose(to))
		good = 0;
	if (good)
		good = posix_replace_file(temporary, destination) == 0;
	if (!good)
		remove(temporary);
	return good;
}

/* a folder's files copied below another, links skipped, and the count of files copied */
static int copy_tree(const char *source, const char *destination, int depth)
{
	void *directory;
	char name[256];
	int copied = 0;

	if (depth > COPY_MAX_DEPTH || !(directory = posix_directory_open(source)))
		return 0;
	posix_make_directory(destination);
	while (posix_directory_next(directory, name, sizeof(name)))
	{
		char from[1100], to[1100];
		struct posix_file_information information;

		if (!name[0] || name[0] == '.' || strchr(name, '/') ||
			snprintf(from, sizeof(from), "%s/%s", source, name) >= (int)sizeof(from) ||
			snprintf(to, sizeof(to), "%s/%s", destination, name) >= (int)sizeof(to) ||
			posix_is_link(from) || posix_stat(from, &information) != 0)
		{
			continue;
		}
		if (information.flags & _posix_file_is_directory)
			copied += copy_tree(from, to, depth + 1);
		else
			copied += copy_file(from, to);
	}
	posix_directory_close(directory);
	return copied;
}

int ae_mac_folders(char *own, unsigned long own_size, char *chupa, unsigned long chupa_size)
{
#ifdef __APPLE__
	return ae_mac_folder_paths(getenv("HOME"), own, own_size, chupa, chupa_size);
#else
	if (own_size)
		own[0] = 0;
	if (chupa_size)
		chupa[0] = 0;
	return 0;
#endif
}

int ae_mac_app_folder(char *path, unsigned long size)
{
	static int migrated;
	char chupa[1100];

	if (!ae_mac_folders(path, size, chupa, sizeof(chupa)))
		return 0;
	posix_make_directory(path);
	/* (a Mac that kept Arena Evolved's settings and saves in ChupathingyCE's folder: copied once, before the settings
	are read) */
	if (!migrated)
	{
		migrated = 1;
		ae_mac_folder_migrate(path, chupa);
	}
	return 1;
}

int ae_mac_folder_migrate(const char *own, const char *chupa)
{
	char own_config[1100], chupa_config[1100];
	char *text;
	int by_ae = 0;
	int copied = 0;
	int index;

	if (!own || !chupa || !is_directory(chupa) ||
		snprintf(own_config, sizeof(own_config), "%s/%s", own, ae_mac_migrated_entries[0]) >= (int)sizeof(own_config) ||
		snprintf(chupa_config, sizeof(chupa_config), "%s/%s", chupa, ae_mac_migrated_entries[0]) >= (int)sizeof(chupa_config))
	{
		return 0;
	}
	text = exists(chupa_config) ? read_text(chupa_config) : NULL;
	by_ae = text && ae_mac_config_written_by_ae(text);
	free(text);
	if (!ae_mac_migration_wanted(exists(own_config), exists(chupa_config), by_ae))
		return 0;
	posix_make_directory(own);
	for (index = 0; index < AE_MAC_MIGRATED_COUNT; index++)
	{
		char from[1100], to[1100];

		if (snprintf(from, sizeof(from), "%s/%s", chupa, ae_mac_migrated_entries[index]) >= (int)sizeof(from) ||
			snprintf(to, sizeof(to), "%s/%s", own, ae_mac_migrated_entries[index]) >= (int)sizeof(to))
		{
			continue;
		}
		if (is_directory(from))
			copied += copy_tree(from, to, 0);
		else if (exists(from))
			copied += copy_file(from, to);
	}
	platform_log("mac folder: copied %d files of Arena Evolved's from %s to %s (the originals stay)", copied, chupa, own);
	return copied;
}

const char *ae_mac_chupa_maps_folder(void)
{
	static char folder[1100];
	static int read;

	if (!read)
	{
		char own[1100], chupa[1100], maps[1200];

		read = 1;
		folder[0] = 0;
		if (ae_mac_folders(own, sizeof(own), chupa, sizeof(chupa)))
		{
			char own_maps[1200];

			snprintf(own_maps, sizeof(own_maps), "%s/maps", own);
			snprintf(maps, sizeof(maps), "%s/maps", chupa);
			if (ae_mac_chupa_maps_wanted(is_directory(own_maps), is_directory(maps)))
				snprintf(folder, sizeof(folder), "%s", maps);
		}
	}
	return folder[0] ? folder : NULL;
}

const char *ae_mac_chupa_read_folder(const char *cursor, char *path, unsigned long size, const char **rest)
{
	char own[1100], chupa[1100];
	const char *name = ae_mac_chupa_read_name(cursor, rest);

	if (!name || !ae_mac_folders(own, sizeof(own), chupa, sizeof(chupa)) ||
		snprintf(path, size, "%s/%s", chupa, name) >= (int)size)
	{
		return NULL;
	}
	return path;
}
