/*
MOD_SOUND_MAP_RATE.C

The map decoder's handling of a sound's rate (custom_edition_sounds.c): a
program of its own, since the mods' sounds are encoded by another unit
(loose_sounds_encode.c) with the same names.
*/

#include "harness.h"
/* Arena Evolved's tag blocks hold their pointers as XPTR fields (the 64-bit
builds keep the Xbox's 32-bit layout: source/cseries/xbox_address.h); this
32-bit harness takes that file's 32-bit form, plain pointers */
#define XPTR(type) type *
#define XBOX_ADDRESS(pointer) ((void *)(pointer))
#define xbox_pointer(address) ((void *)(address))
#define XBOX_NULL 0
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define PIN(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define VALID_INDEX(i, c) ((i) >= 0 && (i) < (c))
#define SET_FLAG(f, b, v) ((f) = (v) ? (f) | (1U << (b)) : (f) & ~(1U << (b)))
#define TAG_BLOCK_GET_ELEMENT(b, i, t) (&((t *)(b)->address)[i])
#define _error_silent 0
#define error(priority, ...) ((void)(priority))
typedef void *byte_swap_data_proc;

#include "types.inc"

/* ---------- the game's, faked */

/* One map sound. Neither an empty range nor a refused rate should
cause a sample read. */
static void const *map_samples;
static long map_bytes;

static void custom_edition_cache_read(long tag_index, long offset, long size, void *buffer)
{
	(void)tag_index;
	CHECK(map_samples && !offset && size == map_bytes, "unexpected map read");
	memcpy(buffer, map_samples, size);
}
static void *custom_edition_cache_tag_next(byte *tag_cache, unsigned long loaded_bytes, unsigned long group_tag,
	unsigned long size, int32_t *tag_index)
{
	(void)loaded_bytes; (void)group_tag; (void)size;
	return ++*tag_index == 0 ? tag_cache : NULL;
}
static void *custom_edition_cache_block_element(byte *tag_cache, unsigned long loaded_bytes, struct tag_block *block,
	long index, unsigned long size)
{
	(void)tag_cache; (void)loaded_bytes;
	return index >= 0 && index < block->count ? (byte *)block->address + index * size : NULL;
}
static char const *custom_edition_cache_tag_name(byte *tag_cache, unsigned long loaded_bytes, int32_t tag_index)
{
	(void)tag_cache; (void)loaded_bytes; (void)tag_index;
	return "sound";
}

/* stb_vorbis (the Ogg decoder custom_edition_sounds.c calls), faked: the "stream" is a fake_vorbis record of 16-bit
frames at its own rate */
struct fake_vorbis
{
	short const *samples;
	int frames;
	int channels;
	unsigned int rate;
	int read;
};
typedef struct fake_vorbis stb_vorbis;
typedef struct { int channels; unsigned int sample_rate; } stb_vorbis_info;
static struct fake_vorbis opened;
static stb_vorbis *stb_vorbis_open_memory(byte const *data, int size, int *error, void *alloc)
{
	(void)size; (void)error; (void)alloc;
	memcpy(&opened, data, sizeof(opened));
	return &opened;
}
static stb_vorbis_info stb_vorbis_get_info(stb_vorbis *vorbis)
{
	stb_vorbis_info info = { vorbis->channels, vorbis->rate };

	return info;
}
static int stb_vorbis_get_frame_short_interleaved(stb_vorbis *vorbis, int channels, short *buffer, int shorts)
{
	int count = vorbis->frames - vorbis->read;

	CHECK(shorts >= count * channels, "no room for the stream");
	memcpy(buffer, vorbis->samples + vorbis->read * channels, (size_t)count * channels * sizeof(short));
	vorbis->read += count;
	return count;
}
static void stb_vorbis_close(stb_vorbis *vorbis) { (void)vorbis; }
#define mcc_loading_pulse() ((void)0)
#define mcc_loading_stage(stage) ((void)0)
#define mcc_loading_update(stage, done, count) ((void)(done), (void)(count))

typedef int (*cache_file_read_proc)(void *context, uint32_t offset, uint32_t size, void *buffer);
struct cache_file_source { void *context; cache_file_read_proc read; uint32_t size; };
struct resource_map_item { uint32_t data_offset; uint32_t size; char const *name; };
struct resource_map { struct cache_file_source *source; int type; int32_t item_count; struct resource_map_item *items;
	char *names; };
enum { _resource_map_sounds = 2, _cache_file_status_ok = 0 };
static int resource_map_open(struct cache_file_source *source, int type, struct resource_map *map)
{ (void)source; (void)type; (void)map; return 1; }
static void resource_map_close(struct resource_map *map) { (void)map; }
static boolean custom_edition_resource_map_file_path(short type, char *path) { (void)type; (void)path; return FALSE; }
#define csstrcasecmp strcasecmp

/* the map's tags and the mods' memory */
static long tag_loaded(unsigned long group_tag, char const *name) { (void)group_tag; (void)name; return NONE; }
static char *tag_get_name(long tag_index) { (void)tag_index; return "sound\\test"; }
static unsigned long memory_left = 512UL * 1024 * 1024;
static unsigned long mods_memory_left(void) { return memory_left; }
/* the game's seeded random (real_math.c's: a linear congruential step) */
static short seed_random_range(unsigned long *seed, short lower, short upper)
{
	*seed = *seed * 1664525UL + 1013904223UL;
	return (short)(lower + (short)(((*seed >> 16) & 0xFFFF) * (unsigned long)(upper - lower) >> 16));
}
static real real_seed_random(unsigned long *seed)
{
	*seed = *seed * 1664525UL + 1013904223UL;
	return (real)((*seed >> 16) & 0xFFFF) / 65536.f;
}

static unsigned long current_seed;
static unsigned long *get_global_local_random_seed_address(void) { return &current_seed; }

enum { MONO = 0, STEREO = 1, RATE_22 = 0, RATE_44 = 1, PCM = 0, OGG = 3 };
/* (declared by custom_edition_cache.h) */
boolean custom_edition_sounds_decode_tags(byte *tag_cache, unsigned long loaded_bytes, long decoded_offset,
	unsigned long decoded_limit, byte const *tags, long tag_count, void (*progress)(long done, long total));
#include "under_test.inc"

int main(void)
{
		struct sound_definition sound = { 0 };
		struct sound_pitch_range ranges[2] = { 0 };
		struct sound_permutation sample = { 0 };
		short frames[64] = { 0 };
		struct fake_vorbis stream = { frames, 32, 2, 22050, 0 };

		sound.sample_rate = NONE;
		sound.compression = SOUND_COMPRESSION_XBOX_ADPCM;
		sound.pitch_ranges.count = 2;
		sound.pitch_ranges.address = ranges;
		CHECK(custom_edition_sounds_decode((byte *)&sound, sizeof(sound), 1, 0, 0, NULL), "empty ranges refused");
		CHECK(sound.sample_rate == RATE_22 && !ranges[0].permutations.count, "empty sound needs a valid header");
		ranges[1].permutations.count = 1;
		ranges[1].permutations.address = &sample;
		sample.compression = SOUND_COMPRESSION_XBOX_ADPCM;
		sample.samples.size = 72;
		sound.encoding = STEREO;
		sound.sample_rate = NONE;
		CHECK(custom_edition_sounds_decode((byte *)&sound, sizeof(sound), 1, 0, 0, NULL), "map refused");
		CHECK(!sound.pitch_ranges.count, "raw samples played at a guessed rate");
		sound.pitch_ranges.count = 2;
		sound.sample_rate = RATE_44 << 8;
		CHECK(custom_edition_sounds_decode((byte *)&sound, sizeof(sound), 1, 0, 0, NULL), "swapped rate refused");
		CHECK(sound.sample_rate == RATE_44 && sound.pitch_ranges.count == 2, "swapped rate lost");
		sound.sample_rate = RATE_44;
		CHECK(custom_edition_sounds_decode((byte *)&sound, sizeof(sound), 1, 0, 0, NULL), "known rate refused");
		CHECK(sound.sample_rate == RATE_44 && sample.samples.size == 72, "known rate or samples changed");
		sound.sample_rate = NONE;
		sample.compression = SOUND_COMPRESSION_OGG_VORBIS;
		map_samples = &stream;
		sample.samples.size = map_bytes = sizeof(stream);
		CHECK(custom_edition_sounds_decode((byte *)&sound, sizeof(sound), 1, 0, 1024, NULL), "Vorbis refused");
		CHECK(sound.sample_rate == RATE_44 && sound.pitch_ranges.count == 2 &&
			sample.compression == SOUND_COMPRESSION_XBOX_ADPCM && sample.samples.size == 72,
			"stereo Vorbis lost its stream rate");
		custom_edition_sounds_dispose();
		return 0;
}
