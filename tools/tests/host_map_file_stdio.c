/* host_memory_files.c's host_map_* for the tests that build host_mcc_hash.c or
host_file_share.c without the hosts' file layer (tools/test_host_mcc_hash.py,
test_host_file_share.py, test_steam_client.py): their maps are plain files,
read as they are */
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
