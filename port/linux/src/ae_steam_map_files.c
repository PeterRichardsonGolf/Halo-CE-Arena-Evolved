/*
AE_STEAM_MAP_FILES.C

The host's reads of a map (host_memory_files.h's host_map_*: host_mcc_hash.c's fingerprints) in the desktop game,
whose maps are plain files, read as they are.
*/
#ifdef HALO_STEAM_CLIENT

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "host_memory_files.h"

#ifdef _WIN32
#define MAP_SEEK(file, offset) _fseeki64(file, (long long)(offset), SEEK_SET)
#define MAP_SEEK_END(file) _fseeki64(file, 0, SEEK_END)
#define MAP_TELL(file) _ftelli64(file)
#else
#define MAP_SEEK(file, offset) fseeko(file, (off_t)(offset), SEEK_SET)
#define MAP_SEEK_END(file) fseeko(file, 0, SEEK_END)
#define MAP_TELL(file) ((long long)ftello(file))
#endif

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

	if (MAP_SEEK(file->file, offset))
		return -EIO;
	got = fread(buffer, 1, count, file->file);
	return got < count && ferror(file->file) ? -EIO : (long long)got;
}

long long host_map_size(struct host_map_file *file)
{
	/* (every read seeks to its own offset first) */
	if (MAP_SEEK_END(file->file))
		return -1;
	return MAP_TELL(file->file);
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

#endif
