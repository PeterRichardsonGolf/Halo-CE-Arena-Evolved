/*
AE_MEDAL_PACK.C

The medals' pictures and names from the player's MCC install (ae_medal_pack.h). The files' formats are read by
ae_medal_pack_rules.c, which checks every length and offset against the file: a file that is cut short, changed by an update or
not what it should be gives no picture and the medal is shown by its name.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmap_group.h"
#include "cache/texture_cache.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.h"

#include "../src/ae_mcc.h"
#include "../src/port_config.h"
#include "../src/ae_ce_art.h"
#include "../src/ae_medal_art.h"

#include "../src/ae_draw.h"
#include "ae_medal_draw_rules.h"
#include "ae_medal_pack.h"
#include "ae_medal_pack_rules.h"
#include "ae_medals.h"

void platform_log(char const *format, ...);

/* (bitmaps.c's _bitmap_format_a8r8g8b8, which no header has: hud_item_timers.c's glyphs the same) */
#define MEDAL_BITMAP_FORMAT 11

/* the most each file may be (they are 137 KB, 1.8 MB and 340 KB in MCC): a file larger than this is not the one */
#define MAXIMUM_INDEX_BYTES (4 * 1024 * 1024)
#define MAXIMUM_PIXELS_BYTES (32 * 1024 * 1024)
#define MAXIMUM_CAREER_BYTES (16 * 1024 * 1024)

enum { PICTURE_UNTRIED, PICTURE_HAS, PICTURE_NONE };

static struct
{
	boolean tried;
	unsigned char *index;
	size_t index_size;
	unsigned char *pixels;
	size_t pixels_size;
	char *career;
	size_t career_size;
	/* each medal: whether it has a picture in the files, the record it is, the texture made for it */
	unsigned char state[AE_MEDAL_COUNT];
	float caption[AE_MEDAL_COUNT][3];
	struct ae_medal_record record[AE_MEDAL_COUNT];
	/* the medals MCC has no picture for, where AE has its own (port/assets/medals): the table's place plus one, else 0 */
	unsigned char art[AE_MEDAL_COUNT];
	/* the medals with neither, where Content Evolved's set has the same medal (port/assets/ce_medals): ae_ce_art's place plus one, else 0 */
	unsigned short ce[AE_MEDAL_COUNT];
	struct bitmap_data *bitmap[AE_MEDAL_COUNT];
	boolean bitmap_failed[AE_MEDAL_COUNT];
} pack;

/* the post-game report's images (ae_medal_pack_menu_image), made once and kept */
static int menu_image[AE_MEDAL_COUNT];
static boolean menu_image_failed[AE_MEDAL_COUNT];
/* Content Evolved's picture of a medal: ae_ce_art's place plus one and the record of its size; 0 for none */
static unsigned short ce_art_find(int medal, struct ae_medal_record *record)
{
	char name[AE_MEDAL_NAME_SIZE];
	unsigned int index;

	if (ae_medal_ce_art_name_from_key(ae_medal_key(medal), name, sizeof(name)) < 1)
		return 0;
	for (index = 0; index < ae_ce_art_count && index < 65535; index++)
	{
		struct ae_ce_art const *art = &ae_ce_art[index];

		if (art->name && !strcmp(art->name, name) && art->rgba && art->width > 0 && art->width <= AE_MEDAL_PICTURE_MOST &&
			art->height > 0 && art->height <= AE_MEDAL_PICTURE_MOST)
		{
			memset(record, 0, sizeof(*record));
			record->width = art->width;
			record->height = art->height;
			return (unsigned short)(index + 1);
		}
	}
	return 0;
}

/* the pixels of a stand-in picture (AE's own, else Content Evolved's), raw RGBA at its record's size; NULL when the medal uses MCC's */
static unsigned char const *stand_in_rgba(int medal)
{
	if (pack.art[medal])
		return (unsigned char const *)ae_medal_art[pack.art[medal] - 1].rgba;
	if (pack.ce[medal])
		return (unsigned char const *)ae_ce_art[pack.ce[medal] - 1].rgba;
	return NULL;
}

/* game.mcc_use as the files were read under it (the setting changed in a run, as a TEST RUN's setup line does: read again) */
static int mcc_use_read;

/* a whole file, no larger than most bytes; NULL for none (missing, empty, too large, not read to its end) */
FILE *ae_mcc_install_open(char const *path);

static void *read_file(char const *path, size_t most, size_t *size)
{
	/* (a path of the host, not one of the game's drives) */
	FILE *file = ae_mcc_install_open(path);
	unsigned char *data = NULL;
	long length;

	*size = 0;
	if (!file)
		return NULL;
	if (fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 && (size_t)length <= most && fseek(file, 0, SEEK_SET) == 0)
	{
		data = malloc((size_t)length);
		if (data && fread(data, 1, (size_t)length, file) == (size_t)length)
			*size = (size_t)length;
		else
		{
			if (data)
				free(data);
			data = NULL;
		}
	}
	fclose(file);
	return data;
}

/* a file under the install's data folder: the folder as Steam names it on Linux (data/ui, lower case) first, then as
on Windows (Data/UI); a case-sensitive file system finds only the one that is there */
static void *read_install_file(char const *root, char const *lower, char const *upper, size_t most, size_t *size)
{
	char path[AE_MCC_PATH_SIZE + 64];
	void *data;

	snprintf(path, sizeof(path), "%s/data/%s", root, lower);
	if ((data = read_file(path, most, size)) != NULL)
		return data;
	snprintf(path, sizeof(path), "%s/Data/%s", root, upper);
	return read_file(path, most, size);
}

int halo_server_mode(void);

static void files_read(void)
{
	char const *root;

	if (pack.tried)
		return;
	pack.tried = TRUE;
	mcc_use_read = ae_mcc_use();
	/* (game.mcc_use no: the player has asked for none of MCC's files to be read) */
	if (ae_mcc_use() == AE_MCC_USE_NO || !(root = ae_mcc_root()))
	{
		platform_log("medals: no MCC folder to take the pictures from: the medals are shown by name");
		if (ae_mcc_use() == AE_MCC_USE_NO)
			platform_log("ae mcc: hidden for this test (game.mcc_use no)");
		return;
	}
	pack.index = read_install_file(root, "ui/texturepacks/medalstexturepack.perm.bin", "UI/texturepacks/medalstexturepack.perm.bin",
		MAXIMUM_INDEX_BYTES, &pack.index_size);
	pack.pixels = read_install_file(root, "ui/texturepacks/medalstexturepack.temp.bin", "UI/texturepacks/medalstexturepack.temp.bin",
		MAXIMUM_PIXELS_BYTES, &pack.pixels_size);
	pack.career = read_install_file(root, "careerdb/careerdb.xml", "careerdb/careerdb.xml", MAXIMUM_CAREER_BYTES, &pack.career_size);
	if (!pack.index || !pack.pixels || !pack.career || ae_medal_index_count(pack.index, pack.index_size) < 1 ||
		!ae_medal_pixels_valid(pack.pixels, pack.pixels_size))
	{
		platform_log("medals: MCC's medal pictures could not be read from %s: the medals are shown by name", root);
		/* (the game's free halts on a null) */
		if (pack.index)
			free(pack.index);
		if (pack.pixels)
			free(pack.pixels);
		if (pack.career)
			free(pack.career);
		pack.index = NULL;
		pack.pixels = NULL;
		pack.career = NULL;
		return;
	}
	platform_log("medals: %d pictures in MCC's folder %s", ae_medal_index_count(pack.index, pack.index_size), root);
}

/* AE's own picture of a medal, which MCC's files have none of: the table's place plus one, and the record of its size; 0 for none */
static unsigned char own_art_find(int medal, struct ae_medal_record *record)
{
	char name[AE_MEDAL_NAME_SIZE];
	unsigned int index;

	if (ae_medal_art_name_from_key(ae_medal_key(medal), name, sizeof(name)) < 1)
		return 0;
	for (index = 0; index < ae_medal_art_count && index < 255; index++)
	{
		struct ae_medal_art const *art = &ae_medal_art[index];

		if (art->name && !strcmp(art->name, name) && art->rgba && art->width > 0 && art->width <= AE_MEDAL_PICTURE_MOST &&
			art->height > 0 && art->height <= AE_MEDAL_PICTURE_MOST)
		{
			memset(record, 0, sizeof(*record));
			record->width = art->width;
			record->height = art->height;
			return (unsigned char)(index + 1);
		}
	}
	return 0;
}

/* game.mcc_use changed since MCC's files were read (a TEST RUN plays a test with MCC hidden and then with it back): what was read is
forgotten and read again, with every picture and image made from it */
static void follow_mcc_use(void)
{
	static unsigned long seen = (unsigned long)-1;

	if (seen == config_changes())
		return;
	seen = config_changes();
	if (!pack.tried || ae_mcc_use() == mcc_use_read)
		return;
	if (pack.index)
		free(pack.index);
	if (pack.pixels)
		free(pack.pixels);
	if (pack.career)
		free(pack.career);
	/* (the textures and menu images made from the old files: released, not forgotten) */
	{
		int medal;

		for (medal = 0; medal < AE_MEDAL_COUNT; medal++)
		{
			if (pack.bitmap[medal])
			{
				if (pack.bitmap[medal]->hardware_format)
					rasterizer_bitmap_delete(pack.bitmap[medal]);
				bitmap_delete(pack.bitmap[medal]);
			}
			if (menu_image[medal])
				ae_draw_image_release(menu_image[medal]);
		}
	}
	memset(&pack, 0, sizeof(pack));
	memset(menu_image, 0, sizeof(menu_image));
	memset(menu_image_failed, 0, sizeof(menu_image_failed));
	platform_log("medals: game.mcc_use changed: MCC's files are read again");
}

boolean ae_medal_pack_has_picture(int medal)
{
	char icon[AE_MEDAL_NAME_SIZE];
	char const *key;
	int found;

	if (medal < 0 || medal >= AE_MEDAL_COUNT)
		return FALSE;
	follow_mcc_use();
	if (pack.state[medal] != PICTURE_UNTRIED)
		return (boolean)(pack.state[medal] == PICTURE_HAS);
	files_read();
	pack.state[medal] = PICTURE_NONE;
	key = ae_medal_key(medal);
	if (!key)
		return FALSE;
	if (!pack.index || !pack.pixels || !pack.career ||
		!ae_medal_career_icon(pack.career, pack.career_size, key, icon, sizeof(icon)) ||
		(found = ae_medal_index_find(pack.index, pack.index_size, icon)) < 0 ||
		!ae_medal_index_record(pack.index, pack.index_size, found, &pack.record[medal]) ||
		!ae_medal_record_fits(&pack.record[medal], pack.pixels_size))
	{
		/* (no MCC files, or none for this medal: AE's own picture where it has one, else Content Evolved's, for every player) */
		if ((pack.art[medal] = own_art_find(medal, &pack.record[medal])) != 0 ||
			(pack.ce[medal] = ce_art_find(medal, &pack.record[medal])) != 0)
		{
			pack.state[medal] = PICTURE_HAS;
			return TRUE;
		}
		platform_log("medals: no picture for %s", key);
		return FALSE;
	}
	pack.state[medal] = PICTURE_HAS;
	return TRUE;
}

boolean ae_medal_pack_has_mcc_picture(int medal)
{
	/* (MCC's own picture: the files were read and have it; not the stand-ins, which are used where they have none) */
	return (boolean)ae_medal_pack_is_mcc_picture(ae_medal_pack_has_picture(medal), pack.art[medal] || pack.ce[medal]);
}

/* the texture: the picture in the corner of a 128 square (a power of two, as the game's bitmaps are), premultiplied by its alpha
as the HUD's blend takes it. NULL when it cannot be made */
static struct bitmap_data *bitmap_make(int medal)
{
	struct ae_medal_record const *record = &pack.record[medal];
	unsigned char *rgba = malloc((size_t)record->width * record->height * 4);
	struct bitmap_data *bitmap = NULL;

	if (!rgba)
		return NULL;
	if (stand_in_rgba(medal))
	{
		/* (a stand-in's: raw pixels, as the generated table holds them) */
		memcpy(rgba, stand_in_rgba(medal), (size_t)record->width * record->height * 4);
	}
	else if (!ae_medal_decode_bc3(pack.pixels + record->offset, record->size, record->width, record->height, rgba))
	{
		free(rgba);
		return NULL;
	}
	ae_medal_caption_color(rgba, record->width, record->height, pack.caption[medal]);
	bitmap = bitmap_2d_new(AE_MEDAL_PICTURE_MOST, AE_MEDAL_PICTURE_MOST, 0, MEDAL_BITMAP_FORMAT);
	if (bitmap && (!bitmap->base_address || !rasterizer_bitmap_new(bitmap)))
	{
		bitmap_delete(bitmap);
		bitmap = NULL;
	}
	if (bitmap)
	{
		unsigned int x, y;

		for (y = 0; y < AE_MEDAL_PICTURE_MOST; y++)
		{
			pixel32 *row = (pixel32 *)bitmap_2d_address(bitmap, 0, (short)y, 0);

			for (x = 0; x < AE_MEDAL_PICTURE_MOST; x++)
			{
				if (x < record->width && y < record->height)
				{
					unsigned char const *in = rgba + ((size_t)y * record->width + x) * 4;
					unsigned int alpha = in[3];

					row[x] = (pixel32)((alpha << 24) | (((unsigned int)in[0] * alpha / 255u) << 16) |
						(((unsigned int)in[1] * alpha / 255u) << 8) | ((unsigned int)in[2] * alpha / 255u));
				}
				else
					row[x] = 0;
			}
		}
		rasterizer_bitmap_changed(bitmap);
	}
	free(rgba);
	return bitmap;
}

struct bitmap_data const *ae_medal_pack_picture(int medal, real_rectangle2d *clip)
{
	if (!ae_medal_pack_has_picture(medal))
		return NULL;
	if (!pack.bitmap[medal] && !pack.bitmap_failed[medal])
	{
		pack.bitmap[medal] = bitmap_make(medal);
		if (!pack.bitmap[medal])
		{
			pack.bitmap_failed[medal] = TRUE;
			platform_log("medals: no texture for %s: its name is shown", ae_medal_key(medal));
		}
	}
	/* (none without a renderer: debug.null_renderer) */
	if (!pack.bitmap[medal] || !_texture_cache_bitmap_get_hardware_format(pack.bitmap[medal], FALSE, TRUE))
		return NULL;
	clip->x0 = 0.0f;
	clip->y0 = 0.0f;
	clip->x1 = (real)pack.record[medal].width / (real)AE_MEDAL_PICTURE_MOST;
	clip->y1 = (real)pack.record[medal].height / (real)AE_MEDAL_PICTURE_MOST;
	return pack.bitmap[medal];
}

/* (the post-game report's: the medal's picture for AE's menus' drawing, an RGBA image of its own size made once and kept, and made
again when the drawing freed it for a newer one; 0 for none: menu_image, above) */

int ae_medal_pack_menu_image(int medal)
{
	struct ae_medal_record const *record;
	unsigned char *rgba;
	int id;

	if (medal < 0 || medal >= AE_MEDAL_COUNT || menu_image_failed[medal] || !ae_draw_available() ||
		!ae_medal_pack_has_picture(medal))
		return 0;
	/* (an image the drawing freed for a newer one is made again: the MEDALS page shows more than its 64) */
	if (menu_image[medal] && ae_draw_image_live(menu_image[medal]))
		return menu_image[medal];
	record = &pack.record[medal];
	rgba = malloc((size_t)record->width * record->height * 4);
	if (!rgba)
		return 0;
	if (stand_in_rgba(medal))
		memcpy(rgba, stand_in_rgba(medal), (size_t)record->width * record->height * 4);
	else if (!ae_medal_decode_bc3(pack.pixels + record->offset, record->size, record->width, record->height, rgba))
	{
		free(rgba);
		menu_image_failed[medal] = TRUE;
		return 0;
	}
	id = ae_draw_image_load(rgba, (int)record->width, (int)record->height);
	free(rgba);
	if (!id)
		menu_image_failed[medal] = TRUE;
	menu_image[medal] = id;
	return id;
}

void ae_medal_pack_caption(int medal, real_argb_color *color)
{
	/* (no colour taken from a picture, whether there is no MCC or the picture is not made yet: AE's own, by the medal's family) */
	if (medal >= 0 && medal < AE_MEDAL_COUNT && pack.caption[medal][0] == 0.0f && pack.caption[medal][1] == 0.0f &&
		pack.caption[medal][2] == 0.0f)
	{
		ae_medal_family_color(ae_medal_key(medal), pack.caption[medal]);
	}
	color->red = medal >= 0 && medal < AE_MEDAL_COUNT ? pack.caption[medal][0] : 1.0f;
	color->green = medal >= 0 && medal < AE_MEDAL_COUNT ? pack.caption[medal][1] : 1.0f;
	color->blue = medal >= 0 && medal < AE_MEDAL_COUNT ? pack.caption[medal][2] : 1.0f;
}

void ae_medal_pack_preload(void)
{
	int medal;

	if (halo_server_mode())
		return;
	for (medal = 0; medal < AE_MEDAL_COUNT; medal++)
	{
		real_rectangle2d clip;

		if (ae_medal_pack_has_picture(medal))
			ae_medal_pack_picture(medal, &clip);
	}
}

void ae_medal_pack_name(int medal, wchar_t *name, int size, boolean upper)
{
	char text[AE_MEDAL_NAME_SIZE * 2];
	int index, length;

	if (!name || size < 1)
		return;
	name[0] = 0;
	if (medal < 0 || medal >= AE_MEDAL_COUNT)
		return;
	length = ae_medal_name_from_key(ae_medal_key(medal), text, sizeof(text), upper);
	for (index = 0; index < length && index < size - 1; index++)
		name[index] = (wchar_t)(unsigned char)text[index];
	name[index] = 0;
}

/* (each medal's line, read from the career list once: 0 not yet, 1 read, 2 none) */
static char desc_text[AE_MEDAL_COUNT][AE_MEDAL_DESC_SIZE];
static unsigned char desc_state[AE_MEDAL_COUNT];

int ae_medal_pack_desc(int medal, char *out, int size)
{
	char const *key;

	if (!out || size < 1)
		return 0;
	out[0] = 0;
	if (medal < 0 || medal >= AE_MEDAL_COUNT)
		return 0;
	if (!desc_state[medal])
	{
		files_read();
		key = ae_medal_key(medal);
		desc_state[medal] = key && pack.career &&
			ae_medal_career_desc(pack.career, pack.career_size, key, desc_text[medal], sizeof(desc_text[medal])) ? 1 : 2;
	}
	if (desc_state[medal] != 1)
		return 0;
	snprintf(out, (size_t)size, "%s", desc_text[medal]);
	return 1;
}
