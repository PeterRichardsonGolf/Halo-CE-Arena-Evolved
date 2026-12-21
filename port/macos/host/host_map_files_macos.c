/*
HOST_MAP_FILES_MACOS.C

The host's own reads of a map (host_memory_files.h's host_map_*: host_mcc_hash.c)
on macOS, whose host has not the Android host's memory files nor its packed maps
(host_packed_maps.c is left out: tools/macos_build.py): its maps are plain files,
read as they are (as tools/tests/host_map_file_stdio.c's).
*/
#include "host_memory_files.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

struct host_map_file
{
	FILE *file;
};

struct host_map_file *host_map_open(const char *path)
{
	struct host_map_file *file = malloc(sizeof(*file));

	if (file && !(file->file = fopen(path, "rb")))
	{
		free(file);
		file = NULL;
	}
	return file;
}

long long host_map_read_at(struct host_map_file *file, void *buffer, size_t count, unsigned long long offset)
{
	size_t got;

	if (fseeko(file->file, (off_t)offset, SEEK_SET))
		return -EIO;
	got = fread(buffer, 1, count, file->file);
	return got < count && ferror(file->file) ? -EIO : (long long)got;
}

long long host_map_size(struct host_map_file *file)
{
	struct stat information;

	return fstat(fileno(file->file), &information) ? -1 : (long long)information.st_size;
}

void host_map_close(struct host_map_file *file)
{
	if (!file)
		return;
	fclose(file->file);
	free(file);
}

int host_map_stat(const char *path, struct stat *out)
{
	return stat(path, out) ? -errno : 0;
}
