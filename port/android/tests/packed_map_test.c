/*
PACKED_MAP_TEST.C

Tests of maps packed with zstd (port/android/host/packed_map.c): a map
written and read back at any offset, frame by frame; a file's kind by its
first bytes; and packed files that are not what their table says (cut short,
a frame changed, a table that does not add up) refused. Built with
host_zstd.c and run by tools/test_packed_map.py; exits nonzero on a failure.
*/

#include "../host/packed_map.h"
#include "../../third_party/zstd/lib/zstd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			failures++; \
		} \
	} while (0)

/* a map's bytes (compressible, and none two frames alike), and the packed
file in memory */
struct buffers
{
	unsigned char *map;
	size_t map_size, taken;
	unsigned char *file;
	size_t file_size, file_room;
	unsigned long stop_after;
	unsigned long sources;
};

static long long source(void *context, void *buffer, size_t count)
{
	struct buffers *b = context;
	/* (in odd pieces, as a reader may hand them) */
	size_t piece = count > 70001 ? 70001 : count;

	if (piece > b->map_size - b->taken)
		piece = b->map_size - b->taken;
	memcpy(buffer, b->map + b->taken, piece);
	b->taken += piece;
	return (long long)piece;
}

static int sink(void *context, const void *buffer, size_t count)
{
	struct buffers *b = context;

	if (b->file_size + count > b->file_room)
	{
		b->file_room = (b->file_size + count) * 2;
		b->file = realloc(b->file, b->file_room);
	}
	memcpy(b->file + b->file_size, buffer, count);
	b->file_size += count;
	return 1;
}

static int stop(void *context)
{
	struct buffers *b = context;

	return b->stop_after && ++b->sources > b->stop_after;
}

static int read_file(void *context, uint64_t offset, void *buffer, size_t count)
{
	struct buffers *b = context;

	if (offset > b->file_size || count > b->file_size - offset)
		return 0;
	memcpy(buffer, b->file + offset, count);
	return 1;
}

static void make_map(struct buffers *b, size_t size)
{
	size_t index;
	unsigned state = 1;

	memset(b, 0, sizeof(*b));
	b->map = malloc(size);
	b->map_size = size;
	memcpy(b->map, "daeh", 4);
	for (index = 4; index < size; index++)
	{
		state = state * 1103515245u + 12345u;
		/* (runs of a few values: it packs, but not to nothing) */
		b->map[index] = (unsigned char)((state >> 16) % 7 + (index / 4096) % 13);
	}
}

/* every byte of the map read back through the frames */
static int read_back(struct buffers *b, struct packed_map *map)
{
	unsigned char *scratch = malloc(PACKED_MAP_FRAME_MAXIMUM);
	unsigned char *out = malloc(PACKED_MAP_FRAME_MAXIMUM);
	unsigned long frame;
	int ok = 1;

	for (frame = 0; frame < map->frame_count && ok; frame++)
	{
		size_t size = packed_map_frame_read(map, frame, read_file, b, scratch, out, NULL);

		ok = size && map->map_offsets[frame] + size <= b->map_size &&
			!memcmp(out, b->map + map->map_offsets[frame], size);
	}
	free(scratch);
	free(out);
	return ok;
}

static void test_round_trip(void)
{
	struct buffers b;
	struct packed_map map;
	uint64_t size;
	unsigned char *copy;

	make_map(&b, 3 * PACKED_MAP_FRAME_SIZE + 12345);
	CHECK(packed_map_write(source, sink, stop, &b, 3, &size));
	CHECK(size == b.map_size);
	CHECK(b.file_size < b.map_size);
	CHECK(packed_map_kind(b.file, b.file_size, b.file_size) == _packed_map_packed);
	CHECK(packed_map_open(&map, read_file, &b, b.file_size));
	CHECK(map.frame_count == 4 && map.map_size == b.map_size);
	CHECK(packed_map_frame_of(&map, 0) == 0);
	CHECK(packed_map_frame_of(&map, PACKED_MAP_FRAME_SIZE - 1) == 0);
	CHECK(packed_map_frame_of(&map, PACKED_MAP_FRAME_SIZE) == 1);
	CHECK(packed_map_frame_of(&map, b.map_size - 1) == 3);
	CHECK(read_back(&b, &map));
	/* (zstd itself unpacks the whole file: the seek table is a skippable
	frame) */
	copy = malloc(b.map_size);
	CHECK(ZSTD_decompress(copy, b.map_size, b.file, b.file_size) == b.map_size &&
		!memcmp(copy, b.map, b.map_size));
	free(copy);
	packed_map_close(&map);
	free(b.map);
	free(b.file);
}

/* a map of exactly whole frames: no empty frame after them */
static void test_whole_frames(void)
{
	struct buffers b;
	struct packed_map map;
	uint64_t size;

	make_map(&b, 2 * PACKED_MAP_FRAME_SIZE);
	CHECK(packed_map_write(source, sink, NULL, &b, 1, &size));
	CHECK(packed_map_open(&map, read_file, &b, b.file_size));
	CHECK(map.frame_count == 2 && map.map_size == b.map_size);
	CHECK(read_back(&b, &map));
	packed_map_close(&map);
	free(b.map);
	free(b.file);
}

static void test_stopped(void)
{
	struct buffers b;
	uint64_t size;

	make_map(&b, 3 * PACKED_MAP_FRAME_SIZE);
	b.stop_after = 2;
	CHECK(!packed_map_write(source, sink, stop, &b, 1, &size));
	CHECK(size == 2 * PACKED_MAP_FRAME_SIZE);
	free(b.map);
	free(b.file);
}

static void test_bad_files_refused(void)
{
	struct buffers b;
	struct packed_map map;
	uint64_t size;
	unsigned char *scratch = malloc(PACKED_MAP_FRAME_MAXIMUM);
	unsigned char *out = malloc(PACKED_MAP_FRAME_MAXIMUM);
	size_t whole;

	make_map(&b, 2 * PACKED_MAP_FRAME_SIZE + 99);
	CHECK(packed_map_write(source, sink, NULL, &b, 1, &size));
	whole = b.file_size;
	/* cut short */
	CHECK(!packed_map_open(&map, read_file, &b, whole - 1));
	CHECK(!packed_map_open(&map, read_file, &b, 10));
	/* a frame's byte changed: its checksum (or zstd's) refuses it */
	CHECK(packed_map_open(&map, read_file, &b, whole));
	b.file[map.file_offsets[1] + 40] ^= 0x5A;
	CHECK(!packed_map_frame_read(&map, 1, read_file, &b, scratch, out, NULL));
	CHECK(packed_map_frame_read(&map, 0, read_file, &b, scratch, out, NULL));
	b.file[map.file_offsets[1] + 40] ^= 0x5A;
	packed_map_close(&map);
	/* the frame count in the footer past the table */
	b.file[whole - 9] += 1;
	CHECK(!packed_map_open(&map, read_file, &b, whole));
	b.file[whole - 9] -= 1;
	/* a frame's size in the table that does not add up to the file */
	{
		size_t entry = whole - 9 - 3 * 12;

		b.file[entry] += 1;
		CHECK(!packed_map_open(&map, read_file, &b, whole));
		b.file[entry] -= 1;
	}
	/* a frame said to unpack to more than a frame may */
	{
		size_t entry = whole - 9 - 3 * 12;

		b.file[entry + 7] = 0x7F;
		CHECK(!packed_map_open(&map, read_file, &b, whole));
	}
	free(scratch);
	free(out);
	free(b.map);
	free(b.file);
}

static void test_kinds(void)
{
	unsigned char head[16] = { 'd', 'a', 'e', 'h', 5, 0, 0, 0, 0, 0, 0x10, 0 };

	/* an Xbox map, packed: its header's size (1 MB) larger than the file */
	CHECK(packed_map_kind(head, 16, 300000) == _packed_map_xbox_zlib);
	/* ... unpacked */
	CHECK(packed_map_kind(head, 16, 0x100000) == _packed_map_plain);
	/* a Custom Edition map */
	head[4] = 0x61;
	head[5] = 0x02;
	CHECK(packed_map_kind(head, 16, 300000) == _packed_map_plain);
	CHECK(packed_map_kind(head, 16, 100) == _packed_map_other);
	CHECK(packed_map_kind((const unsigned char *)"\x28\xB5\x2F\xFD", 4, 100) == _packed_map_packed);
	CHECK(packed_map_kind((const unsigned char *)"PK\x03\x04", 4, 100000) == _packed_map_other);
}

int main(void)
{
	test_round_trip();
	test_whole_frames();
	test_stopped();
	test_bad_files_refused();
	test_kinds();
	if (failures)
	{
		printf("%d failures\n", failures);
		return 1;
	}
	printf("all passed\n");
	return 0;
}
