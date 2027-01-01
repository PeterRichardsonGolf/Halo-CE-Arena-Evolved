/*
MAP_DOWNLOAD_ARCHIVE.H

Read the selected map into the download worker's existing partial file.
The callback reports the current stage and returns zero on cancellation.
*/

#ifndef MAP_DOWNLOAD_ARCHIVE_H
#define MAP_DOWNLOAD_ARCHIVE_H

#include <stdio.h>

typedef int (*map_archive_progress)(int state, unsigned long received);

int map_archive_receive(FILE *file, char const *url, unsigned long bytes, map_archive_progress progress);

#endif
