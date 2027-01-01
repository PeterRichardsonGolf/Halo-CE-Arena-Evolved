/*
MOD_BITMAPS_FILE.C

One map bitmap tag, one mod file built here byte by byte (big-endian, as a
Halo PC tag file is), spoiled one field at a time.
*/

#include "harness.h"
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define BITMAP_GROUP_TAG 'bitm'
#define CUSTOM_EDITION_BITMAP_HALF_HUD_SCALE_BIT 4
#define CUSTOM_EDITION_BITMAP_QUARTER_HUD_SCALE_BIT 7
#define XBOX_ADDRESS(pointer) ((void *)(pointer))
#define xbox_pointer(address) ((void *)(address))
#define TAG_BLOCK_GET_ELEMENT(block, index, type) ((type *)(block)->address + (index))
#define error(...) ((void)0)
#define console_warning(...) ((void)0)
#define console_printf(...) ((void)0)
#define mods_say() FALSE

struct tag_block { long count; void *address; void *definition; };
struct tag_data { long size; unsigned long pad; long file_offset; void *address; void *definition; };
union point2d { struct { short x, y; }; };
typedef struct { real x0, x1, y0, y1; } real_rectangle2d;
typedef struct { real x, y; } real_point2d;

#include "defines.inc"
#include "types.inc"

struct tag_iterator { long index; };

static struct
{
	struct mod_bitmap_override *overrides;
	long override_count;
	struct mod_bitmap *bitmaps;
	boolean orders_found;
} mod_bitmaps_globals;

/* the fake map: one bitmap tag of one 8x8 bitmap */
static struct bitmap_group map_group;
static struct bitmap_data map_bitmap;
/* the fake mods: one file */
static unsigned char file[4096];
static unsigned long file_size;
static long file_present = 0;
static int flushes;

static int port_mods_file_read(long f, unsigned long offset, void *buffer, unsigned long size)
{
	if (offset > file_size || size > file_size - offset)
		return 0;
	memcpy(buffer, file + offset, size);
	return 1;
}
static int port_mods_file_stamp(long f, unsigned long *size, unsigned long stamp[2])
{
	*size = file_size;
	stamp[0] = stamp[1] = 1;
	return 1;
}
static char const *port_mods_file_path(long f) { return "mods/test/tags/a.bitmap"; }
static char const *port_mods_file_mod(long f) { return "test"; }
static int port_mods_file_flag_team_permutations(long f) { return 0; }
static boolean mods_memory_take(unsigned long size) { return TRUE; }
static void mods_memory_give(unsigned long size) {}
static boolean mods_map_loaded(void) { return TRUE; }
static long mods_tag_file_find(long tag_index, char const *extension) { return file_present ? 0 : NONE; }
static char *tag_get_name(long tag_index) { return "a"; }
static struct bitmap_group *bitmap_group_get(long tag_index) { return &map_group; }
static void tag_iterator_new(struct tag_iterator *iterator, long group) { iterator->index = 0; }
static long tag_iterator_next(struct tag_iterator *iterator) { return iterator->index++ ? NONE : 0; }
static boolean overrides_new(void) { return TRUE; }
static void texture_cache_flush(void) { flushes++; }
static long hud_digits_check(void) { return 0; }
static long hud_bitmaps_check(void) { return 0; }
static long hud_placements_rescale(void) { return 0; }
static void hires_files_find(void) {}
static boolean custom_edition_cache_tags_loaded(void) { return FALSE; }
static boolean custom_edition_loaded_reordered_bitmaps_find(void) { return TRUE; }
static void tag_injector_channels_keep(void) {}

/* (the game's own checks of a bitmap, which have their own tests: here 32-bit 2D bitmaps) */
static boolean bitmap_verify(struct bitmap_data *bitmap, boolean report) { return TRUE; }
static long bitmap_get_pixel_data_size(struct bitmap_data *bitmap) { return 4L * bitmap->width * bitmap->height * bitmap->depth; }
static long rasterizer_xbox_bitmap_get_pixel_data_size(struct bitmap_data *bitmap) { return bitmap_get_pixel_data_size(bitmap); }
static boolean custom_edition_bitmap_drawable(struct bitmap_data *bitmap) { return bitmap->format == 11; }
#define HALO_PORT_TEXTURE_CACHE_SIZE (64UL * 1024 * 1024)

#include "under_test.inc"

static void be16(unsigned long at, unsigned long v) { file[at] = v >> 8; file[at + 1] = v; }
static void be32(unsigned long at, unsigned long v) { be16(at, v >> 16); be16(at + 2, v); }
static void bef(unsigned long at, float v) { unsigned long bits; memcpy(&bits, &v, 4); be32(at, bits); }

#define ROOT_AT 0x40
#define PIXELS_AT (ROOT_AT + 0x6C)
#define SIDE 16
#define PIXELS (SIDE * SIDE * 4)
#define SEQUENCE_AT (PIXELS_AT + PIXELS)
#define SPRITE_AT (SEQUENCE_AT + 0x40)
#define BITMAP_AT (SPRITE_AT + 0x20)

/* a good file: 16x16, one sequence of one sprite of the whole bitmap */
static void good_file(void)
{
	memset(file, 0, sizeof(file));
	file_size = BITMAP_AT + 0x30;
	be32(0x24, BITMAP_GROUP_TAG);
	be32(0x2C, 0x40);
	be16(0x38, 7);
	memcpy(file + 0x3C, "blam", 4);
	be32(ROOT_AT + offsetof(struct bitmap_group, pixel_data.size), PIXELS);
	be32(ROOT_AT + offsetof(struct bitmap_group, sequences.count), 1);
	be32(ROOT_AT + offsetof(struct bitmap_group, bitmaps.count), 1);
	be32(SEQUENCE_AT + offsetof(struct bitmap_group_sequence, sprites.count), 1);
	bef(SPRITE_AT + offsetof(struct bitmap_group_sprite, bounds.x1), 1.f);
	bef(SPRITE_AT + offsetof(struct bitmap_group_sprite, bounds.y1), 1.f);
	be32(BITMAP_AT, BITMAP_GROUP_TAG);
	be16(BITMAP_AT + offsetof(struct bitmap_data, width), SIDE);
	be16(BITMAP_AT + offsetof(struct bitmap_data, height), SIDE);
	be16(BITMAP_AT + offsetof(struct bitmap_data, depth), 1);
	be16(BITMAP_AT + offsetof(struct bitmap_data, format), 11);
}

static struct bitmap_group_sprite map_sprite;
static struct bitmap_group_sequence map_sequence;

static void good_map(void)
{
	memset(&map_group, 0, sizeof(map_group));
	map_bitmap.width = map_bitmap.height = 8;
	map_sprite.bounds.x1 = map_sprite.bounds.y1 = 1.f;
	map_sequence.sprites.count = 1;
	map_sequence.sprites.address = &map_sprite;
	map_group.bitmaps.count = 1;
	map_group.bitmaps.address = &map_bitmap;
	map_group.sequences.count = 1;
	map_group.sequences.address = &map_sequence;
}

static struct mod_bitmap *made_of_file(void)
{
	char const *reason = "";

	return mod_bitmap_new(0, 0, &map_group, &reason);
}

#define REFUSED(what) do { struct mod_bitmap *m = made_of_file(); CHECK(!m, "%s was taken", what); good_file(); } while (0)

int main(int argc, char **argv)
{
	char const *case_name = argv[1];
	static struct mod_bitmap_override overrides[1];
	struct mod_bitmap *made;

	mod_bitmaps_globals.overrides = overrides;
	mod_bitmaps_globals.override_count = 1;
	good_map();
	good_file();

	CASE("accept")
	{
		made = made_of_file();
		CHECK(made, "a good file refused");
		CHECK(made->bitmaps[0].width == SIDE && made->group.sequences.count == 1, "values");
		CHECK(made->hud_scale == .5f, "scale %f", made->hud_scale);
		CHECK(made->pixel_data_offset == PIXELS_AT && made->bitmaps[0].tag_index == 0, "pixels");
	}
	else CASE("header")
	{
		file[0x3C] = 'x'; REFUSED("signature");
		be32(0x24, 'mode'); REFUSED("another group");
		be16(0x38, 6); REFUSED("another version");
		file_size = 0x60; REFUSED("a short file");
	}
	else CASE("truncated")
	{
		unsigned long size;

		for (size = 0; size < BITMAP_AT + 0x30; size++)
		{
			file_size = size;
			REFUSED("a cut file");
		}
		be32(ROOT_AT + offsetof(struct bitmap_group, import_bitmap.size), 0xFFFFFFF0UL); REFUSED("color plate past the end");
		be32(ROOT_AT + offsetof(struct bitmap_group, pixel_data.size), 0xFFFFFFF0UL); REFUSED("pixels past the end");
	}
	else CASE("trailing")
	{
		file_size++; REFUSED("a byte more");
	}
	else CASE("counts")
	{
		be32(ROOT_AT + offsetof(struct bitmap_group, sequences.count), 257); REFUSED("sequences");
		be32(ROOT_AT + offsetof(struct bitmap_group, sequences.count), 0xFFFFFFFFUL); REFUSED("sequences");
		be32(ROOT_AT + offsetof(struct bitmap_group, bitmaps.count), 0); REFUSED("no bitmap");
		be32(ROOT_AT + offsetof(struct bitmap_group, bitmaps.count), 2049); REFUSED("bitmaps");
		be16(ROOT_AT + offsetof(struct bitmap_group, type), 5); REFUSED("group type");
	}
	else CASE("sprites")
	{
		/* (65 sprites, all there: over the limit alone) */
		memmove(file + SPRITE_AT + 65 * 0x20, file + BITMAP_AT, 0x30);
		memset(file + SPRITE_AT + 0x20, 0, 64 * 0x20);
		be32(SEQUENCE_AT + offsetof(struct bitmap_group_sequence, sprites.count), 65);
		file_size = SPRITE_AT + 65 * 0x20 + 0x30;
		REFUSED("65 sprites");
		be16(SPRITE_AT, 1); REFUSED("a sprite of no bitmap");
		be16(SPRITE_AT, 0xFFFF); REFUSED("a negative sprite bitmap");
		be32(SPRITE_AT + offsetof(struct bitmap_group_sprite, bounds.x0), 0x7FC00000UL); REFUSED("NaN bounds");
		be16(SEQUENCE_AT + offsetof(struct bitmap_group_sequence, bitmap_count), 2); REFUSED("sequence past the bitmaps");
	}
	else CASE("pixels")
	{
		be32(BITMAP_AT + offsetof(struct bitmap_data, pixels_offset), 1); REFUSED("pixels past the data");
		be32(BITMAP_AT + offsetof(struct bitmap_data, pixels_offset), 0xFFFFFFFFUL); REFUSED("negative offset");
	}
	else CASE("bitmap")
	{
		be32(BITMAP_AT, 0); REFUSED("signature");
		be16(BITMAP_AT + offsetof(struct bitmap_data, width), 0); REFUSED("width 0");
		be16(BITMAP_AT + offsetof(struct bitmap_data, width), 4097); REFUSED("width 4097");
		be16(BITMAP_AT + offsetof(struct bitmap_data, depth), 2); REFUSED("2D with depth");
		be16(BITMAP_AT + offsetof(struct bitmap_data, format), 4); REFUSED("unused format");
		be16(BITMAP_AT + offsetof(struct bitmap_data, mipmap_count), 5); REFUSED("mipmaps");
	}
	else CASE("layout")
	{
		map_group.sequences.count = 0; REFUSED("other sequences");
		good_map();
		map_sequence.sprites.count = 2; REFUSED("fewer sprites");
		good_map();
		map_bitmap.type = 2; REFUSED("another type");
	}
	else CASE("flags")
	{
		be16(ROOT_AT + offsetof(struct bitmap_group, flags), 0x90);
		made = made_of_file();
		CHECK(made && made->group.flags == 0, "the file's HUD scale flags were kept");
		map_group.flags = 0x10;
		made = made_of_file();
		CHECK(made && made->group.flags == 0x10, "the map's HUD scale flag was lost");
	}
	else CASE("restore")
	{
		struct bitmap_group before = map_group;

		file_present = 1;
		CHECK(mod_bitmaps_update(FALSE, TRUE) == 1 && mod_bitmaps_replace(0), "not played");
		CHECK(memcmp(&map_group, &before, sizeof(before)) && !flushes, "not plugged");
		CHECK(mod_bitmaps_update(TRUE, FALSE) == 0 && !mod_bitmaps_replace(0), "still played");
		CHECK(!memcmp(&map_group, &before, sizeof(before)) && flushes == 1, "the map's bitmap did not come back");
		mod_bitmaps_update(FALSE, FALSE);
		file_present = 0;
		mod_bitmaps_update(FALSE, FALSE);
		CHECK(!memcmp(&map_group, &before, sizeof(before)), "a removed file's bitmap stayed");
	}
	else CASE("kept")
	{
		struct mod_bitmap *first;

		file_present = 1;
		mod_bitmaps_update(FALSE, TRUE);
		first = overrides[0].bitmap;
		mod_bitmaps_update(TRUE, FALSE);
		mod_bitmaps_update(FALSE, FALSE);
		CHECK(overrides[0].bitmap == first, "read again though unchanged");
		file_size++;
		mod_bitmaps_update(FALSE, FALSE);
		CHECK(!overrides[0].bitmap, "a changed file that is bad was played");
	}
	else return 2;
	return 0;
}
