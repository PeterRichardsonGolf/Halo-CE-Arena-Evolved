/*
PACKED_MAP.C

Maps packed with zstd, read and written (packed_map.h). Plain C and
Zstandard's API alone (host_zstd.c builds the library), so that
tools/test_packed_map.py runs it on the build machine.
*/

#include "packed_map.h"

#define ZSTD_STATIC_LINKING_ONLY
#include "../../third_party/zstd/lib/zstd.h"

#include <stdlib.h>
#include <string.h>

/* ---------- constants */

#define ZSTD_FRAME_MAGIC 0xFD2FB528UL
#define SKIPPABLE_MAGIC 0x184D2A5EUL
#define SEEKABLE_MAGIC 0x8F92EAB1UL
#define SEEK_FOOTER_SIZE 9
#define SEEK_ENTRY_SIZE 12
#define CHECKSUM_FLAG 0x80
#define RESERVED_BITS 0x7C
/* more frames than any map has (4 GB of 1 MB frames) */
#define MAXIMUM_FRAMES (4096UL * 1024)
/* an Xbox cache file's header, before its zlib stream: "daeh", its version,
its size unpacked */
#define XBOX_MAP_HEADER_SIZE 0x800
#define XBOX_MAP_VERSION 5

/* xxhash's XXH64, the seek table's checksums (host_zstd.c) */
unsigned long long packed_map_xxh64(const void *data, size_t size);

/* ---------- private */

static uint32_t get32(const unsigned char *bytes)
{
	return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

static void put32(unsigned char *bytes, uint32_t value)
{
	bytes[0] = (unsigned char)value;
	bytes[1] = (unsigned char)(value >> 8);
	bytes[2] = (unsigned char)(value >> 16);
	bytes[3] = (unsigned char)(value >> 24);
}

/* ---------- public */

enum packed_map_kind packed_map_kind(const unsigned char *head, size_t length, uint64_t file_size)
{
	if (length >= 4 && get32(head) == ZSTD_FRAME_MAGIC)
		return _packed_map_packed;
	if (length < 12 || file_size <= XBOX_MAP_HEADER_SIZE || memcmp(head, "daeh", 4))
		return _packed_map_other;
	if (get32(head + 4) == XBOX_MAP_VERSION && get32(head + 8) > file_size)
		return _packed_map_xbox_zlib;
	return _packed_map_plain;
}

int packed_map_open(struct packed_map *map, packed_map_read_proc read, void *context, uint64_t file_size)
{
	unsigned char footer[SEEK_FOOTER_SIZE], head[8];
	unsigned char *entries = NULL;
	uint64_t table_size, data_size;
	unsigned long count, index;
	size_t entry_size;

	memset(map, 0, sizeof(*map));
	if (file_size < 4 + 8 + SEEK_FOOTER_SIZE || !read(context, 0, head, 4) || get32(head) != ZSTD_FRAME_MAGIC ||
		!read(context, file_size - SEEK_FOOTER_SIZE, footer, sizeof(footer)) ||
		get32(footer + 5) != SEEKABLE_MAGIC || (footer[4] & RESERVED_BITS))
	{
		return 0;
	}
	count = get32(footer);
	entry_size = footer[4] & CHECKSUM_FLAG ? SEEK_ENTRY_SIZE : SEEK_ENTRY_SIZE - 4;
	if (!count || count > MAXIMUM_FRAMES)
		return 0;
	/* (the table frame: its magic and size, the entries, the footer) */
	table_size = 8 + (uint64_t)count * entry_size + SEEK_FOOTER_SIZE;
	if (table_size >= file_size || !read(context, file_size - table_size, head, 8) ||
		get32(head) != SKIPPABLE_MAGIC || get32(head + 4) != table_size - 8)
	{
		return 0;
	}
	data_size = file_size - table_size;
	entries = malloc((size_t)count * entry_size);
	map->file_offsets = malloc((count + 1) * sizeof(uint64_t));
	map->map_offsets = malloc((count + 1) * sizeof(uint64_t));
	map->checksums = entry_size == SEEK_ENTRY_SIZE ? malloc(count * sizeof(uint32_t)) : NULL;
	if (!entries || !map->file_offsets || !map->map_offsets || (entry_size == SEEK_ENTRY_SIZE && !map->checksums) ||
		!read(context, file_size - table_size + 8, entries, (size_t)count * entry_size))
	{
		goto bad;
	}
	map->file_offsets[0] = 0;
	map->map_offsets[0] = 0;
	for (index = 0; index < count; index++)
	{
		const unsigned char *entry = entries + (size_t)index * entry_size;
		uint32_t packed = get32(entry);
		uint32_t unpacked = get32(entry + 4);

		/* (every frame of ours holds some of the map, and no more than a
		frame may: a skippable frame of another writer's is not taken) */
		if (!packed || !unpacked || unpacked > PACKED_MAP_FRAME_MAXIMUM ||
			map->file_offsets[index] + packed > data_size)
		{
			goto bad;
		}
		map->file_offsets[index + 1] = map->file_offsets[index] + packed;
		map->map_offsets[index + 1] = map->map_offsets[index] + unpacked;
		if (map->checksums)
			map->checksums[index] = get32(entry + 8);
	}
	if (map->file_offsets[count] != data_size)
		goto bad;
	free(entries);
	map->frame_count = count;
	map->map_size = map->map_offsets[count];
	return 1;

bad:
	free(entries);
	packed_map_close(map);
	return 0;
}

void packed_map_close(struct packed_map *map)
{
	free(map->file_offsets);
	free(map->map_offsets);
	free(map->checksums);
	memset(map, 0, sizeof(*map));
}

unsigned long packed_map_frame_of(const struct packed_map *map, uint64_t offset)
{
	unsigned long low = 0, high = map->frame_count - 1;

	/* (the last frame whose start is at or before the offset) */
	while (low < high)
	{
		unsigned long middle = low + (high - low + 1) / 2;

		if (map->map_offsets[middle] <= offset)
			low = middle;
		else
			high = middle - 1;
	}
	return low;
}

void packed_map_largest(const struct packed_map *map, size_t *packed, size_t *unpacked)
{
	unsigned long index;

	*packed = 0;
	*unpacked = 0;
	for (index = 0; index < map->frame_count; index++)
	{
		size_t this_packed = (size_t)(map->file_offsets[index + 1] - map->file_offsets[index]);
		size_t this_unpacked = (size_t)(map->map_offsets[index + 1] - map->map_offsets[index]);

		if (this_packed > *packed)
			*packed = this_packed;
		if (this_unpacked > *unpacked)
			*unpacked = this_unpacked;
	}
}

size_t packed_map_frame_read(const struct packed_map *map, unsigned long frame, packed_map_read_proc read,
	void *context, void *scratch, void *out, void *dctx)
{
	size_t packed, unpacked, result;
	ZSTD_DCtx *context_made = NULL;

	if (frame >= map->frame_count)
		return 0;
	packed = (size_t)(map->file_offsets[frame + 1] - map->file_offsets[frame]);
	unpacked = (size_t)(map->map_offsets[frame + 1] - map->map_offsets[frame]);
	/* (a frame of ours is no larger packed than the bound of its bytes) */
	if (packed > ZSTD_compressBound(PACKED_MAP_FRAME_MAXIMUM) || packed > PACKED_MAP_FRAME_MAXIMUM ||
		!read(context, map->file_offsets[frame], scratch, packed))
	{
		return 0;
	}
	if (!dctx)
		dctx = context_made = ZSTD_createDCtx();
	if (!dctx)
		return 0;
	result = ZSTD_decompressDCtx(dctx, out, unpacked, scratch, packed);
	ZSTD_freeDCtx(context_made);
	if (ZSTD_isError(result) || result != unpacked ||
		(map->checksums && (uint32_t)packed_map_xxh64(out, unpacked) != map->checksums[frame]))
	{
		return 0;
	}
	return unpacked;
}

int packed_map_write(packed_map_source_proc source, packed_map_sink_proc sink, packed_map_stop_proc stop,
	void *context, int level, uint64_t *map_size)
{
	size_t bound = ZSTD_compressBound(PACKED_MAP_FRAME_SIZE);
	unsigned char *in = malloc(PACKED_MAP_FRAME_SIZE);
	unsigned char *out = malloc(bound);
	unsigned char *entries = NULL;
	unsigned long count = 0, room = 0;
	ZSTD_CCtx *cctx = ZSTD_createCCtx();
	int ok = 0;

	*map_size = 0;
	if (!in || !out || !cctx || ZSTD_isError(ZSTD_CCtx_setParameter(cctx, ZSTD_c_compressionLevel, level)) ||
		ZSTD_isError(ZSTD_CCtx_setParameter(cctx, ZSTD_c_checksumFlag, 1)))
	{
		goto done;
	}
	for (;;)
	{
		size_t filled = 0, packed;

		if (stop && stop(context))
			goto done;
		/* (a whole frame's bytes, however the source hands them) */
		while (filled < PACKED_MAP_FRAME_SIZE)
		{
			long long taken = source(context, in + filled, PACKED_MAP_FRAME_SIZE - filled);

			if (taken < 0)
				goto done;
			if (!taken)
				break;
			filled += (size_t)taken;
		}
		if (!filled)
			break;
		packed = ZSTD_compress2(cctx, out, bound, in, filled);
		if (ZSTD_isError(packed) || packed > 0xFFFFFFFFUL || !sink(context, out, packed))
			goto done;
		if (count == room)
		{
			unsigned char *grown;

			room = room ? room * 2 : 256;
			if (room > MAXIMUM_FRAMES || !(grown = realloc(entries, room * SEEK_ENTRY_SIZE)))
				goto done;
			entries = grown;
		}
		put32(entries + count * SEEK_ENTRY_SIZE, (uint32_t)packed);
		put32(entries + count * SEEK_ENTRY_SIZE + 4, (uint32_t)filled);
		put32(entries + count * SEEK_ENTRY_SIZE + 8, (uint32_t)packed_map_xxh64(in, filled));
		count++;
		*map_size += filled;
		if (filled < PACKED_MAP_FRAME_SIZE)
			break;
	}
	if (!count)
		goto done;
	{
		unsigned char head[8], footer[SEEK_FOOTER_SIZE];

		put32(head, SKIPPABLE_MAGIC);
		put32(head + 4, (uint32_t)(count * SEEK_ENTRY_SIZE + SEEK_FOOTER_SIZE));
		put32(footer, (uint32_t)count);
		footer[4] = CHECKSUM_FLAG;
		put32(footer + 5, SEEKABLE_MAGIC);
		ok = sink(context, head, sizeof(head)) && sink(context, entries, count * SEEK_ENTRY_SIZE) &&
			sink(context, footer, sizeof(footer));
	}

done:
	free(in);
	free(out);
	free(entries);
	ZSTD_freeCCtx(cctx);
	return ok;
}
