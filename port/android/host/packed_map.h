/*
PACKED_MAP.H

Maps packed with zstd on the storage (packed_map.c): Zstandard's seekable
format (its contrib/seekable_format: independent frames of
PACKED_MAP_FRAME_SIZE bytes, then a skippable frame holding the seek table,
with each frame's XXH64 low 32 bits), so a map is read at any offset by
unpacking only the frames there, and `zstd -d` still unpacks the whole file.
What the frames hold is the map as the game reads it: a Custom Edition, HaloMD
or MCC map's bytes as they were, and the game's own Xbox maps unpacked from
their zlib stream (an Xbox map whose size is its header's: the map copy takes
it as it is, cache_files_decompress_windows.c).

Every file read here is untrusted: a table that does not add up to the file,
a frame past PACKED_MAP_FRAME_MAXIMUM or one whose checksum differs is
refused.
*/

#ifndef __HALO_PACKED_MAP_H
#define __HALO_PACKED_MAP_H

#include <stddef.h>
#include <stdint.h>

/* each frame's bytes of the map but the last's */
#define PACKED_MAP_FRAME_SIZE (1024 * 1024)
/* the most a frame read here may unpack to */
#define PACKED_MAP_FRAME_MAXIMUM (8 * 1024 * 1024)
#define PACKED_MAP_LEVEL 19

/* what a file is, by its first bytes and size (packed_map_kind) */
enum packed_map_kind
{
	/* not a map this packs: too short, or another file */
	_packed_map_other,
	/* already packed (zstd's magic first) */
	_packed_map_packed,
	/* one of the game's Xbox maps, zlib-packed after its 2 KB header (its
	header's size larger than the file): packed unpacked */
	_packed_map_xbox_zlib,
	/* any other map ("daeh" first: an Xbox map already unpacked, a Custom
	Edition, HaloMD or MCC map), packed as it is */
	_packed_map_plain,
};

/* a packed file's seek table, as packed_map_open read and checked it */
struct packed_map
{
	unsigned long frame_count;
	/* each frame's offset in the file and in the map (frame_count + 1 of
	each: the last the ends) */
	uint64_t *file_offsets;
	uint64_t *map_offsets;
	uint32_t *checksums;
	uint64_t map_size;
};

/* reads count bytes at offset from what context names: 1 if it read them
all */
typedef int (*packed_map_read_proc)(void *context, uint64_t offset, void *buffer, size_t count);

/* a file's kind, by its first 16 bytes (fewer if the file is shorter:
`length`) and its size */
enum packed_map_kind packed_map_kind(const unsigned char *head, size_t length, uint64_t file_size);

/* reads and checks a packed file's seek table: 1 with it in *map (freed by
packed_map_close), 0 if the file is not a packed map or its table is bad */
int packed_map_open(struct packed_map *map, packed_map_read_proc read, void *context, uint64_t file_size);
void packed_map_close(struct packed_map *map);

/* the frame holding a map offset (below map->map_size) */
unsigned long packed_map_frame_of(const struct packed_map *map, uint64_t offset);

/* the largest of the map's frames, packed and unpacked (the buffers
packed_map_frame_read needs) */
void packed_map_largest(const struct packed_map *map, size_t *packed, size_t *unpacked);

/* unpacks frame `frame` into out, its compressed bytes read into scratch
(each as large as packed_map_largest says, at least): its size, or 0 if it
could not be read, does not unpack or its checksum differs. dctx: a
ZSTD_DCtx the caller keeps (NULL makes one each time). */
size_t packed_map_frame_read(const struct packed_map *map, unsigned long frame, packed_map_read_proc read,
	void *context, void *scratch, void *out, void *dctx);

/* ---------- writing */

/* takes up to count bytes of the map in order into buffer: how many (0 at
its end), or -1 on an error */
typedef long long (*packed_map_source_proc)(void *context, void *buffer, size_t count);
/* writes count bytes at the end of the packed file: 1 if it did */
typedef int (*packed_map_sink_proc)(void *context, const void *buffer, size_t count);
/* 1 to stop (asked between frames) */
typedef int (*packed_map_stop_proc)(void *context);

/* packs a whole map, PACKED_MAP_FRAME_SIZE bytes a frame at level, then
the seek table: 1, or 0 (stopped, or a read, write or pack failed) with
*map_size what it had taken. Its memory: two frames and one ZSTD_CCtx. */
int packed_map_write(packed_map_source_proc source, packed_map_sink_proc sink, packed_map_stop_proc stop,
	void *context, int level, uint64_t *map_size);

#endif
