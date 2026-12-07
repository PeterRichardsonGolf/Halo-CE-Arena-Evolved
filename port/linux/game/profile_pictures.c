/*
PROFILE_PICTURES.C

A Tag Injector profile's pictures (profile_pictures.h).

Files, in the data folder's tag_pictures (d:\tag_pictures):
- <hash>.png: a picture, PROFILE_PICTURE_WIDTH by PROFILE_PICTURE_HEIGHT,
  8-bit RGBA (opaque: the game's decoder reads that kind alone), rows Paeth-filtered and deflated (the game's own zlib). Its
  hash is the first 16 bytes of its BLAKE2b-512, as hex, as the server
  checks it (Node's blake2b512).
- <profile id>.txt: what is known of a profile's pictures, lines of
  "OCEP 1" then
    pic <hash> <tags> <chosen: 0 or 1>   a picture taken of it, newest first,
                                         with the set of tags it had then
    asked <tags>                         the set its PICTURES list last asked
                                         for pictures of
    uploaded <hash>...                   the chosen ones the server has, in
                                         their order
    server <hash>...                     (a downloaded one) the owner's
  A set of tags is a hash (16 hex digits, FNV-1a) of each tag's group, path
  and map, in the profile's order: its settings and edits are not in it, so
  a profile's values changed keep its pictures new, and a tag added or taken
  out makes them old.

The shots (TAKE PICTURES) are taken by a camera of this file's (main.c draws
the frame from profile_pictures_camera), low beside the weapons' benches or
the AI's lines (firing_range_picture_area), at SHOT_WEAPONS_HEIGHT or
SHOT_AI_HEIGHT, from the south along their rows, SHOT_NEAR from the nearest, looking at
their middle, inside the range's walls (a camera outside the level draws
nothing). The AI stand in their model's own pose meanwhile
(firing_range_posed): some of their animations put them under the floor. The frame
is read back as the Map Manager's shots are (map_pictures.c's hook hands it
here): its middle, 16 by 9, averaged down.
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries/errors.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "camera/observer.h"
#include "game/game.h"
#include "game/players.h"
#include "input/input.h"
#include "interface/hud_messaging.h"
#include "interface/interface.h"
#include "interface/ui_widget.h"
#include "main/main.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.h"
#include "render/render.h"
#include "scenario/scenario.h"
#include "tag_files/tag_files.h"
#include "text/draw_string.h"
#include "text/font_group.h"
#include "units/unit_control_data.h"
#include "units/units.h"
#include "firing_range.h"
#include "profile_pictures.h"
#include "memory/zlib/zlib.h"
#include "../../third_party/monocypher/monocypher.h"
#include "../src/community_net.h"
#include "../src/hud_hires.h"
#include "../src/server_json.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xtl.h>

/* ---------- constants */

#define PICTURES_FOLDER "d:\\tag_pictures"
#define PICTURES_FORMAT "OCEP 1"
#define PICTURE_PATH_SIZE 256

enum
{
	/* a set of tags, as text */
	TAGS_HASH_SIZE = 17,
	/* a profile's id, as text */
	PROFILE_ID_SIZE = 40,
	/* the server's pictures of a profile, at most */
	SERVER_PICTURES = PROFILE_PICTURES_CHOSEN,

	/* the session's pictures (its panel shows the last of them) */
	SESSION_PICTURES = 16,
	SESSION_THUMBNAILS = 4,
	/* the shots: how long the range is played first (ticks: its weapons laid
	and its AI stood), and how long a shot's camera is held before it is
	taken (frames: its textures loaded) */
	SESSION_START_TICKS = 3 * 30,
	SHOT_SETTLE_FRAMES = 40,
	CAPTURE_TIMEOUT_MILLISECONDS = 3000,

	/* the pictures read into bitmaps, at most, and each's side (the game's
	textures are squares of a power of two) */
	BITMAP_CACHE = 8,
	BITMAP_SIDE = 512,
	/* the pictures waiting to be downloaded, at most; and a picture that
	could not be is not asked for again for so long */
	WANTED_PICTURES = 16,
	WANT_RETRY_MILLISECONDS = 60000,
	/* a picture's answer, at most (its base64 in JSON) */
	PICTURE_ANSWER_BYTES = 640 * 1024,

	/* the profiles' chosen pictures looked at for sending this often, and
	tried again so long after they failed */
	UPLOAD_CHECK_MILLISECONDS = 5000,
	UPLOAD_RETRY_MILLISECONDS = 60000,
};

/* the shots' camera: how high it is (the weapons' twice a player's eyes, the
AI's at them), which way it looks from (each kind's: the weapons from the
south-east, the AI from the south-west, their fronts' side, mostly along
their rows: their length goes away from the camera, which can come nearer),
how far from the nearest of what it frames, its field of view, and how far
inside the range's walls it stays */
#define SHOT_EYE_HEIGHT 0.62f
#define SHOT_WEAPONS_HEIGHT (2.0f * SHOT_EYE_HEIGHT)
#define SHOT_AI_HEIGHT SHOT_EYE_HEIGHT
#define SHOT_NEAR 1.0f
#define SHOT_WEAPONS_AZIMUTH -65.0f
#define SHOT_AI_AZIMUTH -115.0f
#define SHOT_FIELD_OF_VIEW 70.0f
#define SHOT_WALL_MARGIN 0.6f

#define DEGREES(value) ((value) * 0.017453292f)

/* ---------- prototypes */

unsigned long system_milliseconds(void);
long halo_screen_ui_offset_current(void);
void draw_quad(rectangle2d *rectangle, pixel32 color);
int social_send(char const *path, char const *body);
long port_tag_profiles_count(void);
char const *port_tag_profiles_id(long profile);
char const *port_tag_profiles_name(long profile);
char const *port_tag_profiles_folder(long profile);
long port_tag_profiles_find(char const *folder);
long port_tag_profiles_tag_count(long profile);
unsigned long port_tag_profiles_tag_group(long profile, long tag);
char const *port_tag_profiles_tag_name(long profile, long tag);
char const *port_tag_profiles_tag_map(long profile, long tag);
int port_tag_profiles_tag_enabled(long profile, long tag);
int port_tag_profiles_downloaded(long profile);
char const *port_tag_profiles_published(long profile, long *revision);
boolean tag_publish_allowed(long profile);
void tag_publish_player_refresh(void);

/* ---------- structures */

struct pictures_record
{
	/* the profile's id it is of ("": none read) */
	char id[PROFILE_ID_SIZE];
	struct
	{
		char hash[PROFILE_PICTURE_HASH_SIZE];
		char tags[TAGS_HASH_SIZE];
		boolean chosen;
	} pictures[PROFILE_PICTURES_KEPT];
	short count;
	char asked[TAGS_HASH_SIZE];
	char uploaded[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short uploaded_count;
	char server[SERVER_PICTURES][PROFILE_PICTURE_HASH_SIZE];
	short server_count;
};

enum
{
	_session_none,
	/* the range loading, then played a moment */
	_session_waiting,
	/* the shots taken, each by its camera */
	_session_shooting,
	/* USE THESE / TAKE MORE */
	_session_panel,
	/* TAKE MORE: the player walks (unarmed); fire or action takes the view */
	_session_more,
	_session_more_capturing,
	/* USE THESE: going back to the menus */
	_session_leaving,
};

enum
{
	_panel_use,
	_panel_more,
	NUMBER_OF_PANEL_BUTTONS
};

enum
{
	_upload_idle,
	_upload_declaring,
	_upload_sending,
};

/* ---------- globals */

static struct pictures_record record;

static struct
{
	short state;
	char folder[128];
	char id[PROFILE_ID_SIZE];
	char name[64];
	char tags[TAGS_HASH_SIZE];
	/* the range was played (its return to the menus is the session's) */
	boolean entered;
	long start_time;
	/* the shots: their kinds, the one being taken, its frames held */
	short shot_kinds[NUMBER_OF_PROFILE_PICTURES_KINDS];
	short shot_count;
	short shot;
	short shot_frames;
	struct observer_result camera;
	boolean camera_on;
	/* a capture asked for: when, and the frames presented since */
	boolean capturing;
	unsigned long capture_time;
	short capture_frames;
	/* the pictures taken in it, oldest first */
	char taken[SESSION_PICTURES][PROFILE_PICTURE_HASH_SIZE];
	short taken_count;
	/* the panel's buttons (the screen's, as drawn), and the buttons held */
	rectangle2d buttons[NUMBER_OF_PANEL_BUTTONS];
	unsigned long drawn_at;
	boolean held_use;
	boolean held_more;
	boolean held_action;
	short pressed;
	/* what to say on the panel */
	char said[160];
	/* the profile to go back to, once the main menu is open */
	char returning[128];
} session;

static struct
{
	char hash[PROFILE_PICTURE_HASH_SIZE];
	struct bitmap_data *bitmap;
	unsigned long used;
	/* (read and found bad, or not there: not read again) */
	boolean bad;
} bitmaps[BITMAP_CACHE];

static struct
{
	char menu_hash[PROFILE_PICTURE_HASH_SIZE];
	/* the downloads wanted: each picture's profile and hash */
	struct
	{
		char id[PROFILE_ID_SIZE];
		char hash[PROFILE_PICTURE_HASH_SIZE];
	} wanted[WANTED_PICTURES];
	short wanted_count;
	int download_ticket;
	char downloading[PROFILE_PICTURE_HASH_SIZE];
	char failed[WANTED_PICTURES][PROFILE_PICTURE_HASH_SIZE];
	unsigned long failed_at[WANTED_PICTURES];
	short failed_next;
	/* the sending: what is asked, of which profile, the chosen being sent
	and those the server lacks */
	short upload_state;
	int upload_ticket;
	char upload_id[PROFILE_ID_SIZE];
	char upload_chosen[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short upload_chosen_count;
	char upload_missing[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short upload_missing_count;
	unsigned long upload_checked_at;
	char upload_failed_id[PROFILE_ID_SIZE];
	unsigned long upload_failed_at;
} transfer;

/* ---------- private code: files */

static void text_copy(
	char *destination,
	size_t size,
	char const *source)
{
	snprintf(destination, size, "%s", source ? source : "");
}

static boolean hash_valid(
	char const *hash)
{
	short index;

	if (!hash || strlen(hash) != PROFILE_PICTURE_HASH_LENGTH)
		return FALSE;
	for (index = 0; index < PROFILE_PICTURE_HASH_LENGTH; index++)
	{
		char c = hash[index];

		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
			return FALSE;
	}
	return TRUE;
}

static boolean id_valid(
	char const *id)
{
	size_t index;

	if (!id || strlen(id) != 32)
		return FALSE;
	for (index = 0; index < 32; index++)
	{
		char c = id[index];

		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
			return FALSE;
	}
	return TRUE;
}

static void picture_path(
	char const *hash,
	char *path,
	size_t size)
{
	snprintf(path, size, "%s\\%s.png", PICTURES_FOLDER, hash);
}

static boolean picture_present(
	char const *hash)
{
	char path[PICTURE_PATH_SIZE];
	FILE *file;

	if (!hash_valid(hash))
		return FALSE;
	picture_path(hash, path, sizeof(path));
	file = fopen(path, "rb");
	if (!file)
		return FALSE;
	fclose(file);
	return TRUE;
}

/* a picture's bytes read (malloc'd), or NULL */
static unsigned char *picture_read(
	char const *hash,
	long *size)
{
	char path[PICTURE_PATH_SIZE];
	unsigned char *bytes = NULL;
	FILE *file;
	long length;

	*size = 0;
	if (!hash_valid(hash))
		return NULL;
	picture_path(hash, path, sizeof(path));
	file = fopen(path, "rb");
	if (!file)
		return NULL;
	if (fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 && length < 4 * 1024 * 1024 &&
		fseek(file, 0, SEEK_SET) == 0)
	{
		bytes = (unsigned char *)malloc((size_t)length);
		if (bytes && fread(bytes, 1, (size_t)length, file) != (size_t)length)
		{
			free(bytes);
			bytes = NULL;
		}
		*size = bytes ? length : 0;
	}
	fclose(file);
	return bytes;
}

/* the first 16 bytes of the BLAKE2b-512 of bytes, as hex */
static void bytes_hash(
	unsigned char const *bytes,
	size_t size,
	char *hash)
{
	static char const digits[] = "0123456789abcdef";
	uint8_t digest[64];
	short index;

	crypto_blake2b(digest, sizeof(digest), bytes, size);
	for (index = 0; index < PROFILE_PICTURE_HASH_LENGTH / 2; index++)
	{
		hash[index * 2] = digits[digest[index] >> 4];
		hash[index * 2 + 1] = digits[digest[index] & 15];
	}
	hash[PROFILE_PICTURE_HASH_LENGTH] = 0;
}

/* a picture's bytes written as tag_pictures/<hash>.png */
static boolean picture_write(
	unsigned char const *bytes,
	long size,
	char *hash)
{
	char path[PICTURE_PATH_SIZE];
	FILE *file;
	boolean written;

	bytes_hash(bytes, (size_t)size, hash);
	CreateDirectoryA(PICTURES_FOLDER, NULL);
	picture_path(hash, path, sizeof(path));
	file = fopen(path, "wb");
	if (!file)
	{
		error(_error_silent, "profile pictures: %s could not be written", path);
		return FALSE;
	}
	written = fwrite(bytes, 1, (size_t)size, file) == (size_t)size;
	if (fclose(file) != 0)
		written = FALSE;
	if (!written)
		DeleteFileA(path);
	return written;
}

/* ---- a profile's record */

static void record_path(
	char const *id,
	char *path,
	size_t size)
{
	snprintf(path, size, "%s\\%s.txt", PICTURES_FOLDER, id);
}

/* the record of the profile's id read (an empty one when it has none) */
static boolean record_load(
	char const *id)
{
	char path[PICTURE_PATH_SIZE];
	char line[512];
	FILE *file;

	if (!id_valid(id))
	{
		csmemset(&record, 0, sizeof(record));
		return FALSE;
	}
	if (!strcmp(record.id, id))
		return TRUE;
	csmemset(&record, 0, sizeof(record));
	text_copy(record.id, sizeof(record.id), id);
	record_path(id, path, sizeof(path));
	file = fopen(path, "rb");
	if (!file)
		return TRUE;
	if (!fgets(line, sizeof(line), file) || strncmp(line, PICTURES_FORMAT, strlen(PICTURES_FORMAT)))
	{
		fclose(file);
		return TRUE;
	}
	while (fgets(line, sizeof(line), file))
	{
		char *words[8];
		short count = 0;
		char *at = line;

		line[strcspn(line, "\r\n")] = 0;
		while (*at && count < (short)NUMBEROF(words))
		{
			while (*at == ' ')
				*at++ = 0;
			if (!*at)
				break;
			words[count++] = at;
			while (*at && *at != ' ')
				at++;
		}
		if (!count)
			continue;
		if (!strcmp(words[0], "pic") && count >= 4 && hash_valid(words[1]) && record.count < PROFILE_PICTURES_KEPT)
		{
			text_copy(record.pictures[record.count].hash, PROFILE_PICTURE_HASH_SIZE, words[1]);
			text_copy(record.pictures[record.count].tags, TAGS_HASH_SIZE, words[2]);
			record.pictures[record.count].chosen = words[3][0] == '1';
			record.count++;
		}
		else if (!strcmp(words[0], "asked") && count >= 2)
		{
			text_copy(record.asked, sizeof(record.asked), words[1]);
		}
		else if (!strcmp(words[0], "uploaded"))
		{
			short index;

			for (index = 1; index < count && record.uploaded_count < PROFILE_PICTURES_CHOSEN; index++)
			{
				if (hash_valid(words[index]))
					text_copy(record.uploaded[record.uploaded_count++], PROFILE_PICTURE_HASH_SIZE, words[index]);
			}
		}
		else if (!strcmp(words[0], "server"))
		{
			short index;

			for (index = 1; index < count && record.server_count < SERVER_PICTURES; index++)
			{
				if (hash_valid(words[index]))
					text_copy(record.server[record.server_count++], PROFILE_PICTURE_HASH_SIZE, words[index]);
			}
		}
	}
	fclose(file);
	return TRUE;
}

static boolean record_save(
	void)
{
	char path[PICTURE_PATH_SIZE];
	FILE *file;
	short index;
	boolean written;

	if (!id_valid(record.id))
		return FALSE;
	CreateDirectoryA(PICTURES_FOLDER, NULL);
	record_path(record.id, path, sizeof(path));
	file = fopen(path, "wb");
	if (!file)
	{
		error(_error_silent, "profile pictures: %s could not be written", path);
		return FALSE;
	}
	fprintf(file, "%s\n", PICTURES_FORMAT);
	for (index = 0; index < record.count; index++)
		fprintf(file, "pic %s %s %d\n", record.pictures[index].hash, record.pictures[index].tags[0] ?
			record.pictures[index].tags : "-", record.pictures[index].chosen ? 1 : 0);
	if (record.asked[0])
		fprintf(file, "asked %s\n", record.asked);
	fprintf(file, "uploaded");
	for (index = 0; index < record.uploaded_count; index++)
		fprintf(file, " %s", record.uploaded[index]);
	fprintf(file, "\nserver");
	for (index = 0; index < record.server_count; index++)
		fprintf(file, " %s", record.server[index]);
	fprintf(file, "\n");
	written = fclose(file) == 0;
	return written;
}

/* a profile's record, by its index (FALSE for one of no id) */
static boolean record_of(
	long profile)
{
	return profile >= 0 && profile < port_tag_profiles_count() && record_load(port_tag_profiles_id(profile)) &&
		record.id[0];
}

/* the set of a profile's tags (each's group, path and map, in its order) */
static void tags_hash(
	long profile,
	char *text)
{
	unsigned long long hash = 1469598103934665603ULL;
	long count = port_tag_profiles_tag_count(profile);
	long tag;

	for (tag = 0; tag < count; tag++)
	{
		char line[512];
		char const *at;
		unsigned long group = port_tag_profiles_tag_group(profile, tag);

		snprintf(line, sizeof(line), "%08lx|%s|%s\n", group, port_tag_profiles_tag_name(profile, tag),
			port_tag_profiles_tag_map(profile, tag));
		for (at = line; *at; at++)
		{
			char c = *at >= 'A' && *at <= 'Z' ? (char)(*at + 'a' - 'A') : *at;

			hash = (hash ^ (unsigned char)c) * 1099511628211ULL;
		}
	}
	snprintf(text, TAGS_HASH_SIZE, "%016llx", hash);
}

/* a picture taken added to the record (newest first), chosen or not; the
oldest let go when there are too many (a chosen one last) */
static void record_add(
	char const *hash,
	char const *tags,
	boolean chosen)
{
	short index;

	for (index = 0; index < record.count; index++)
	{
		if (!strcmp(record.pictures[index].hash, hash))
			return;
	}
	if (record.count >= PROFILE_PICTURES_KEPT)
	{
		short dropped = NONE;

		for (index = record.count - 1; index >= 0 && dropped == NONE; index--)
		{
			if (!record.pictures[index].chosen)
				dropped = index;
		}
		if (dropped == NONE)
			dropped = record.count - 1;
		memmove(&record.pictures[dropped], &record.pictures[dropped + 1],
			sizeof(record.pictures[0]) * (size_t)(record.count - dropped - 1));
		record.count--;
	}
	memmove(&record.pictures[1], &record.pictures[0], sizeof(record.pictures[0]) * (size_t)record.count);
	text_copy(record.pictures[0].hash, PROFILE_PICTURE_HASH_SIZE, hash);
	text_copy(record.pictures[0].tags, TAGS_HASH_SIZE, tags);
	record.pictures[0].chosen = chosen;
	record.count++;
}

static short record_chosen_count(
	void)
{
	short count = 0;
	short index;

	for (index = 0; index < record.count; index++)
		count += record.pictures[index].chosen;
	return count;
}

/* ---- PNG */

static void png_be32(
	unsigned char *at,
	unsigned long value)
{
	at[0] = (unsigned char)(value >> 24);
	at[1] = (unsigned char)(value >> 16);
	at[2] = (unsigned char)(value >> 8);
	at[3] = (unsigned char)value;
}

/* a chunk of type and data appended at *used */
static void png_chunk(
	unsigned char *out,
	unsigned long *used,
	char const *type,
	unsigned char const *data,
	unsigned long size)
{
	unsigned long crc;

	png_be32(out + *used, size);
	memcpy(out + *used + 4, type, 4);
	if (size)
		memcpy(out + *used + 8, data, size);
	crc = crc32(0L, Z_NULL, 0);
	crc = crc32(crc, out + *used + 4, (uInt)(size + 4));
	png_be32(out + *used + 8 + size, crc);
	*used += size + 12;
}

static unsigned char paeth(
	int a,
	int b,
	int c)
{
	int p = a + b - c;
	int pa = abs(p - a);
	int pb = abs(p - b);
	int pc = abs(p - c);

	return (unsigned char)(pa <= pb && pa <= pc ? a : pb <= pc ? b : c);
}

/* rgba (width by height, 4 bytes a pixel) as a PNG file's bytes (malloc'd):
8-bit RGBA, the kind the game's decoder reads (hud_hires_png_pixels) */
static unsigned char *png_make(
	unsigned char const *rgb,
	long width,
	long height,
	long *size)
{
	unsigned long stride = (unsigned long)width * 4;
	unsigned long raw_size = (stride + 1) * (unsigned long)height;
	unsigned char *raw = (unsigned char *)malloc(raw_size);
	uLongf packed_size = (uLongf)(raw_size + raw_size / 100 + 64);
	unsigned char *packed = (unsigned char *)malloc(packed_size);
	unsigned char *out = NULL;
	unsigned char header[13];
	unsigned long used = 0;
	long y;

	*size = 0;
	if (!raw || !packed)
		goto done;
	/* (each row Paeth-filtered) */
	for (y = 0; y < height; y++)
	{
		unsigned char const *row = rgb + stride * (unsigned long)y;
		unsigned char const *above = y ? row - stride : NULL;
		unsigned char *filtered = raw + (stride + 1) * (unsigned long)y;
		unsigned long x;

		filtered[0] = 4;
		for (x = 0; x < stride; x++)
		{
			int a = x >= 4 ? row[x - 4] : 0;
			int b = above ? above[x] : 0;
			int c = above && x >= 4 ? above[x - 4] : 0;

			filtered[1 + x] = (unsigned char)(row[x] - paeth(a, b, c));
		}
	}
	if (compress2(packed, &packed_size, raw, raw_size, 9) != Z_OK)
		goto done;
	out = (unsigned char *)malloc(8 + 25 + 12 + packed_size + 12);
	if (!out)
		goto done;
	memcpy(out, "\x89PNG\r\n\x1a\n", 8);
	used = 8;
	png_be32(header, (unsigned long)width);
	png_be32(header + 4, (unsigned long)height);
	header[8] = 8;
	header[9] = 6;
	header[10] = 0;
	header[11] = 0;
	header[12] = 0;
	png_chunk(out, &used, "IHDR", header, sizeof(header));
	png_chunk(out, &used, "IDAT", packed, (unsigned long)packed_size);
	png_chunk(out, &used, "IEND", NULL, 0);
	*size = (long)used;
done:
	if (raw)
		free(raw);
	if (packed)
		free(packed);
	return out;
}

/* ---- bitmaps */

static void bitmap_slot_free(
	short slot)
{
	if (bitmaps[slot].bitmap)
		bitmap_delete(bitmaps[slot].bitmap);
	csmemset(&bitmaps[slot], 0, sizeof(bitmaps[slot]));
}

/* a picture's bitmap, read from its file when it is there (NULL: not) */
static struct bitmap_data *bitmap_of(
	char const *hash)
{
	short slot;
	short oldest = 0;
	unsigned char *bytes;
	unsigned char *pixels;
	unsigned long width;
	unsigned long height;
	long size;
	struct bitmap_data *bitmap;
	unsigned long pixel_index;

	if (!hash_valid(hash))
		return NULL;
	for (slot = 0; slot < BITMAP_CACHE; slot++)
	{
		if (!strcmp(bitmaps[slot].hash, hash))
		{
			bitmaps[slot].used = system_milliseconds();
			return bitmaps[slot].bitmap;
		}
		if (bitmaps[slot].used < bitmaps[oldest].used)
			oldest = slot;
	}
	bytes = picture_read(hash, &size);
	if (!bytes)
		return NULL;
	pixels = hud_hires_png_pixels(bytes, (unsigned long)size, &width, &height);
	free(bytes);
	bitmap_slot_free(oldest);
	text_copy(bitmaps[oldest].hash, PROFILE_PICTURE_HASH_SIZE, hash);
	bitmaps[oldest].used = system_milliseconds();
	if (!pixels || !width || !height || width > 2048 || height > 2048)
	{
		if (pixels)
			hud_hires_png_pixels_free(pixels);
		bitmaps[oldest].bad = TRUE;
		error(_error_silent, "profile pictures: %s is not a picture", hash);
		return NULL;
	}
	/* (a square of a power of two, as the game's textures are: the picture
	stretched over it, and drawn stretched back to its shape) */
	bitmap = bitmap_2d_new(BITMAP_SIDE, BITMAP_SIDE, 0, 11);
	if (bitmap && !rasterizer_bitmap_new(bitmap))
	{
		bitmap_delete(bitmap);
		bitmap = NULL;
	}
	if (!bitmap || !bitmap->base_address)
	{
		if (bitmap)
			bitmap_delete(bitmap);
		hud_hires_png_pixels_free(pixels);
		bitmaps[oldest].bad = TRUE;
		return NULL;
	}
	for (pixel_index = 0; pixel_index < BITMAP_SIDE * BITMAP_SIDE; pixel_index++)
	{
		/* (bilinear, each texel's middle in the picture's pixels) */
		real fx = ((real)(pixel_index % BITMAP_SIDE) + 0.5f) * (real)width / BITMAP_SIDE - 0.5f;
		real fy = ((real)(pixel_index / BITMAP_SIDE) + 0.5f) * (real)height / BITMAP_SIDE - 0.5f;
		long x0 = (long)PIN((long)floor(fx), 0, (long)width - 1);
		long y0 = (long)PIN((long)floor(fy), 0, (long)height - 1);
		long x1 = MIN(x0 + 1, (long)width - 1);
		long y1 = MIN(y0 + 1, (long)height - 1);
		real ax = PIN(fx - (real)x0, 0.0f, 1.0f);
		real ay = PIN(fy - (real)y0, 0.0f, 1.0f);
		pixel32 color = 0xFF000000UL;
		short channel;

		for (channel = 0; channel < 3; channel++)
		{
			real top = pixels[(y0 * (long)width + x0) * 4 + channel] * (1.0f - ax) +
				pixels[(y0 * (long)width + x1) * 4 + channel] * ax;
			real bottom = pixels[(y1 * (long)width + x0) * 4 + channel] * (1.0f - ax) +
				pixels[(y1 * (long)width + x1) * 4 + channel] * ax;
			long value = (long)(top * (1.0f - ay) + bottom * ay + 0.5f);

			color |= (pixel32)PIN(value, 0, 255) << (16 - channel * 8);
		}
		((pixel32 *)xbox_pointer(bitmap->base_address))[pixel_index] = color;
	}
	hud_hires_png_pixels_free(pixels);
	rasterizer_bitmap_changed(bitmap);
	bitmaps[oldest].bitmap = bitmap;
	return bitmap;
}

/* ---- the downloads */

static boolean download_failed_lately(
	char const *hash)
{
	unsigned long now = system_milliseconds();
	short index;

	for (index = 0; index < WANTED_PICTURES; index++)
	{
		if (!strcmp(transfer.failed[index], hash) && now - transfer.failed_at[index] < WANT_RETRY_MILLISECONDS)
			return TRUE;
	}
	return FALSE;
}

static void download_failed(
	char const *hash)
{
	text_copy(transfer.failed[transfer.failed_next], PROFILE_PICTURE_HASH_SIZE, hash);
	transfer.failed_at[transfer.failed_next] = system_milliseconds();
	transfer.failed_next = (short)((transfer.failed_next + 1) % WANTED_PICTURES);
}

static void download_want(
	char const *id,
	char const *hash)
{
	short index;

	if (!id_valid(id) || !hash_valid(hash) || !strcmp(transfer.downloading, hash) || download_failed_lately(hash))
		return;
	for (index = 0; index < transfer.wanted_count; index++)
	{
		if (!strcmp(transfer.wanted[index].hash, hash))
			return;
	}
	if (transfer.wanted_count >= WANTED_PICTURES)
		return;
	text_copy(transfer.wanted[transfer.wanted_count].id, PROFILE_ID_SIZE, id);
	text_copy(transfer.wanted[transfer.wanted_count].hash, PROFILE_PICTURE_HASH_SIZE, hash);
	transfer.wanted_count++;
}

static void downloads_tick(
	void)
{
	if (transfer.download_ticket)
	{
		/* (the answer: one at a time) */
		static char answer[PICTURE_ANSWER_BYTES];
		int status = 0;
		int result = community_net_poll(transfer.download_ticket, &status, answer, PICTURE_ANSWER_BYTES);

		if (result == _community_net_waiting)
			return;
		transfer.download_ticket = 0;
		{
			boolean kept = FALSE;

			if (result == _community_net_answered && status == 200)
			{
				struct server_json_document document;

				if (server_json_parse(&document, answer, (int)strlen(answer), 8))
				{
					int data = server_json_member(&document, 0, "data");
					int png = data >= 0 ? server_json_member(&document, data, "png") : -1;
					char *text = (char *)malloc(PICTURE_ANSWER_BYTES);
					unsigned char *bytes = (unsigned char *)malloc(PICTURE_ANSWER_BYTES);

					if (png >= 0 && text && bytes && server_json_get_string(&document, png, text, PICTURE_ANSWER_BYTES))
					{
						int size = server_base64_decode(text, bytes, PICTURE_ANSWER_BYTES);
						char hash[PROFILE_PICTURE_HASH_SIZE];

						if (size > 8 && !memcmp(bytes, "\x89PNG", 4))
						{
							bytes_hash(bytes, (size_t)size, hash);
							kept = !strcmp(hash, transfer.downloading) && picture_write(bytes, size, hash);
						}
					}
					if (text)
						free(text);
					if (bytes)
						free(bytes);
					server_json_document_free(&document);
				}
			}
			if (!kept)
			{
				error(_error_silent, "profile pictures: %s could not be downloaded (%d)", transfer.downloading, status);
				download_failed(transfer.downloading);
			}
			else
			{
				short slot;

				/* (read again: it was not there) */
				for (slot = 0; slot < BITMAP_CACHE; slot++)
				{
					if (!strcmp(bitmaps[slot].hash, transfer.downloading))
						bitmap_slot_free(slot);
				}
			}
			transfer.downloading[0] = 0;
		}
		return;
	}
	while (transfer.wanted_count)
	{
		char server[256];
		char url[512];
		char id[PROFILE_ID_SIZE];
		char hash[PROFILE_PICTURE_HASH_SIZE];

		text_copy(id, sizeof(id), transfer.wanted[0].id);
		text_copy(hash, sizeof(hash), transfer.wanted[0].hash);
		transfer.wanted_count--;
		memmove(&transfer.wanted[0], &transfer.wanted[1], sizeof(transfer.wanted[0]) * (size_t)transfer.wanted_count);
		if (picture_present(hash))
			continue;
		if (!community_net_address(server, sizeof(server)))
			return;
		(void)server; /* (the community server asked, with the community services' consent: community_net_send) */
		snprintf(url, sizeof(url), "/tag-profiles/%s/pictures/%s", id, hash);
		transfer.download_ticket = community_net_send(url, NULL, NULL);
		if (transfer.download_ticket)
			text_copy(transfer.downloading, sizeof(transfer.downloading), hash);
		else
			download_failed(hash);
		return;
	}
}

/* ---- the sending of chosen pictures */

/* the chosen pictures of the record, in its order */
static short record_chosen(
	char hashes[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE])
{
	short count = 0;
	short index;

	for (index = 0; index < record.count && count < PROFILE_PICTURES_CHOSEN; index++)
	{
		if (record.pictures[index].chosen)
			text_copy(hashes[count++], PROFILE_PICTURE_HASH_SIZE, record.pictures[index].hash);
	}
	return count;
}

static boolean record_chosen_uploaded(
	void)
{
	char chosen[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short count = record_chosen(chosen);
	short index;

	if (count != record.uploaded_count)
		return FALSE;
	for (index = 0; index < count; index++)
	{
		if (strcmp(chosen[index], record.uploaded[index]))
			return FALSE;
	}
	return TRUE;
}

/* a profile whose chosen pictures the server is to have: published (the
server has it), the player's own */
static boolean upload_wanted(
	long profile)
{
	long sent = 0;
	char const *visibility = port_tag_profiles_published(profile, &sent);

	return !port_tag_profiles_downloaded(profile) && tag_publish_allowed(profile) && visibility && visibility[0] &&
		sent > 0 && record_of(profile) && !record_chosen_uploaded();
}

static void upload_fail(
	char const *why)
{
	error(_error_silent, "profile pictures: %s's pictures were not sent: %s", transfer.upload_id, why);
	text_copy(transfer.upload_failed_id, sizeof(transfer.upload_failed_id), transfer.upload_id);
	transfer.upload_failed_at = system_milliseconds();
	transfer.upload_state = _upload_idle;
	transfer.upload_ticket = 0;
}

/* the next picture the server lacks sent; all sent: the record says so */
static void upload_next(
	void)
{
	char path[128];
	unsigned char *bytes;
	long size;
	char *text;
	struct server_json json;

	if (!transfer.upload_missing_count)
	{
		short index;

		if (record_load(transfer.upload_id))
		{
			record.uploaded_count = transfer.upload_chosen_count;
			for (index = 0; index < transfer.upload_chosen_count; index++)
				text_copy(record.uploaded[index], PROFILE_PICTURE_HASH_SIZE, transfer.upload_chosen[index]);
			record_save();
		}
		error(_error_silent, "profile pictures: %s's %d pictures are the server's", transfer.upload_id,
			transfer.upload_chosen_count);
		/* (a creator profile shown asked for again: its pictures with it) */
		tag_publish_player_refresh();
		transfer.upload_state = _upload_idle;
		return;
	}
	bytes = picture_read(transfer.upload_missing[0], &size);
	if (!bytes)
	{
		upload_fail("a picture's file is gone");
		return;
	}
	text = (char *)malloc((size_t)(4 * ((size + 2) / 3) + 1));
	if (!text)
	{
		free(bytes);
		upload_fail("no memory");
		return;
	}
	server_base64_encode(bytes, (int)size, text);
	free(bytes);
	server_json_begin(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "png", text);
	server_json_object_end(&json);
	free(text);
	snprintf(path, sizeof(path), "/tag-profiles/%s/pictures/%s", transfer.upload_id, transfer.upload_missing[0]);
	transfer.upload_ticket = social_send(path, server_json_text(&json));
	server_json_free(&json);
	if (!transfer.upload_ticket)
	{
		upload_fail("not sent");
		return;
	}
	transfer.upload_state = _upload_sending;
}

static void uploads_tick(
	void)
{
	unsigned long now = system_milliseconds();

	if (transfer.upload_state != _upload_idle)
	{
		int status = 0;
		char answer[2048];
		int result = community_net_poll(transfer.upload_ticket, &status, answer, sizeof(answer));

		if (result == _community_net_waiting)
			return;
		transfer.upload_ticket = 0;
		if (result != _community_net_answered || status != 200)
		{
			char why[96];

			snprintf(why, sizeof(why), "the server answered %d: %.60s", status, result == _community_net_answered ?
				answer : "");
			upload_fail(why);
			return;
		}
		if (transfer.upload_state == _upload_declaring)
		{
			struct server_json_document document;
			short index;

			transfer.upload_missing_count = 0;
			if (server_json_parse(&document, answer, (int)strlen(answer), 8))
			{
				int data = server_json_member(&document, 0, "data");
				int missing = data >= 0 ? server_json_member(&document, data, "missing") : -1;

				for (index = 0; missing >= 0 && index < PROFILE_PICTURES_CHOSEN; index++)
				{
					int element = server_json_element(&document, missing, index);
					char hash[PROFILE_PICTURE_HASH_SIZE + 8];

					if (element < 0)
						break;
					if (server_json_get_string(&document, element, hash, sizeof(hash)) && hash_valid(hash))
						text_copy(transfer.upload_missing[transfer.upload_missing_count++], PROFILE_PICTURE_HASH_SIZE,
							hash);
				}
				server_json_document_free(&document);
			}
			upload_next();
			return;
		}
		/* (one sent: the next) */
		transfer.upload_missing_count--;
		memmove(&transfer.upload_missing[0], &transfer.upload_missing[1],
			sizeof(transfer.upload_missing[0]) * (size_t)transfer.upload_missing_count);
		upload_next();
		return;
	}
	if (now - transfer.upload_checked_at < UPLOAD_CHECK_MILLISECONDS)
		return;
	transfer.upload_checked_at = now;
	{
		long profile;

		for (profile = 0; profile < port_tag_profiles_count(); profile++)
		{
			char path[128];
			struct server_json json;
			short index;

			if (!strcmp(port_tag_profiles_id(profile), transfer.upload_failed_id) &&
				now - transfer.upload_failed_at < UPLOAD_RETRY_MILLISECONDS)
			{
				continue;
			}
			if (!upload_wanted(profile))
				continue;
			text_copy(transfer.upload_id, sizeof(transfer.upload_id), record.id);
			transfer.upload_chosen_count = record_chosen(transfer.upload_chosen);
			server_json_begin(&json);
			server_json_object_begin(&json, NULL);
			server_json_array_begin(&json, "pictures");
			for (index = 0; index < transfer.upload_chosen_count; index++)
				server_json_string(&json, NULL, transfer.upload_chosen[index]);
			server_json_array_end(&json);
			server_json_object_end(&json);
			snprintf(path, sizeof(path), "/tag-profiles/%s/pictures", transfer.upload_id);
			transfer.upload_ticket = social_send(path, server_json_text(&json));
			server_json_free(&json);
			if (!transfer.upload_ticket)
				return;
			transfer.upload_state = _upload_declaring;
			return;
		}
	}
}

/* ---------- private code: the session */

static void session_say(
	char const *text)
{
	wchar_t wide[160];
	short index;

	for (index = 0; text[index] && index < (short)NUMBEROF(wide) - 1; index++)
		wide[index] = (wchar_t)(unsigned char)text[index];
	wide[index] = 0;
	hud_print_message(0, wide);
}

/* a camera at position looking forward, as main.c draws a window's */
static void camera_set(
	real_point3d const *position,
	real_vector3d const *forward)
{
	struct observer_result *camera = &session.camera;
	real_vector3d look = *forward;
	real length = (real)sqrt(look.i * look.i + look.j * look.j + look.k * look.k);
	real along;

	if (length < 0.0001f)
		return;
	look.i /= length;
	look.j /= length;
	look.k /= length;
	csmemset(camera, 0, sizeof(*camera));
	camera->position = *position;
	scenario_location_from_point(&camera->location, &camera->position);
	camera->forward = look;
	/* (up: the world's, less what of it is along forward) */
	along = look.k;
	camera->up.i = -look.i * along;
	camera->up.j = -look.j * along;
	camera->up.k = 1.0f - look.k * along;
	length = (real)sqrt(camera->up.i * camera->up.i + camera->up.j * camera->up.j + camera->up.k * camera->up.k);
	if (length < 0.0001f)
	{
		camera->up.i = 1.0f;
		camera->up.j = 0.0f;
		camera->up.k = 0.0f;
	}
	else
	{
		camera->up.i /= length;
		camera->up.j /= length;
		camera->up.k /= length;
	}
	camera->field_of_view = DEGREES(SHOT_FIELD_OF_VIEW);
	session.camera_on = TRUE;
}

/* the camera of a shot of the kind's (the range's weapons or its AI): at its
height (the weapons' twice a player's eyes, the AI's at them), SHOT_NEAR from
the nearest of them (their rows' south end), from the south along their
rows, looking at their middle: the nearest large, the rest going away;
inside the walls */
static boolean shot_camera(
	short kind)
{
	real_rectangle3d area;
	real_rectangle3d room;
	real_point3d middle;
	real_point3d position;
	real_vector3d forward;
	real azimuth = DEGREES(kind == _profile_pictures_kind_weapons ? SHOT_WEAPONS_AZIMUTH : SHOT_AI_AZIMUTH);

	if (!firing_range_picture_area(kind, &area, &room))
		return FALSE;
	middle.x = (area.x0 + area.x1) * 0.5f;
	middle.y = (area.y0 + area.y1) * 0.5f;
	middle.z = (area.z0 + area.z1) * 0.5f;
	position.x = middle.x + SHOT_NEAR * (real)cos(azimuth);
	position.y = area.y0 + SHOT_NEAR * (real)sin(azimuth);
	position.z = kind == _profile_pictures_kind_weapons ? SHOT_WEAPONS_HEIGHT : SHOT_AI_HEIGHT;
	position.x = PIN(position.x, room.x0 + SHOT_WALL_MARGIN, room.x1 - SHOT_WALL_MARGIN);
	position.y = PIN(position.y, room.y0 + SHOT_WALL_MARGIN, room.y1 - SHOT_WALL_MARGIN);
	forward.i = middle.x - position.x;
	forward.j = middle.y - position.y;
	forward.k = middle.z - position.z;
	camera_set(&position, &forward);
	return TRUE;
}

static void capture_begin(
	void)
{
	session.capturing = TRUE;
	session.capture_frames = 0;
	session.capture_time = system_milliseconds();
}

/* the shots planned: one of each kind the profile and the range have */
static void shots_plan(
	void)
{
	long profile = port_tag_profiles_find(session.folder);
	boolean kinds[NUMBER_OF_PROFILE_PICTURES_KINDS] = { FALSE, FALSE };
	real_rectangle3d area;
	real_rectangle3d room;
	short kind;

	session.shot_count = 0;
	session.shot = 0;
	session.shot_frames = 0;
	if (profile != NONE)
		profile_pictures_required(profile, kinds);
	for (kind = 0; kind < NUMBER_OF_PROFILE_PICTURES_KINDS; kind++)
	{
		if (kinds[kind] && firing_range_picture_area(kind, &area, &room))
			session.shot_kinds[session.shot_count++] = kind;
	}
	error(_error_silent, "profile pictures: %d shots of %s", session.shot_count, session.folder);
}

/* the panel up, saying text */
static void panel_open(
	char const *text)
{
	session.state = _session_panel;
	session.camera_on = FALSE;
	session.held_use = TRUE;
	session.held_more = TRUE;
	session.pressed = NONE;
	text_copy(session.said, sizeof(session.said), text);
}

/* (each frame) the session moved on */
static void session_update(
	void)
{
	if (session.state == _session_none || session.state == _session_leaving)
		return;
	if (!firing_range_active())
	{
		/* (the range left another way: its pictures kept) */
		if (session.entered)
		{
			text_copy(session.returning, sizeof(session.returning), session.folder);
			session.state = _session_none;
			session.camera_on = FALSE;
			session.capturing = FALSE;
		}
		return;
	}
	if (!session.entered)
	{
		session.entered = TRUE;
		session.start_time = game_time_get();
	}
	if (session.capturing && system_milliseconds() - session.capture_time > CAPTURE_TIMEOUT_MILLISECONDS)
	{
		session.capturing = FALSE;
		error(_error_silent, "profile pictures: the frame was never read back");
		panel_open("Pictures cannot be taken with this renderer.");
		return;
	}
	switch (session.state)
	{
	case _session_waiting:
		if (local_player_get_player_index(0) == NONE ||
			player_get(local_player_get_player_index(0))->unit_index == NONE ||
			game_time_get() - session.start_time < SESSION_START_TICKS)
		{
			return;
		}
		shots_plan();
		if (!session.shot_count)
		{
			panel_open("Nothing of this profile is laid out in the range: TAKE MORE to take your own.");
			return;
		}
		session.state = _session_shooting;
		shot_camera(session.shot_kinds[0]);
		break;
	case _session_shooting:
		if (session.capturing)
			return;
		if (++session.shot_frames >= SHOT_SETTLE_FRAMES)
			capture_begin();
		break;
	default:
		break;
	}
}

/* (a capture's frame written) the session goes on */
static void session_captured(
	char const *hash)
{
	if (hash && session.taken_count < SESSION_PICTURES)
		text_copy(session.taken[session.taken_count++], PROFILE_PICTURE_HASH_SIZE, hash);
	else if (hash)
	{
		memmove(&session.taken[0], &session.taken[1], sizeof(session.taken[0]) * (SESSION_PICTURES - 1));
		text_copy(session.taken[SESSION_PICTURES - 1], PROFILE_PICTURE_HASH_SIZE, hash);
	}
	if (session.state == _session_shooting)
	{
		session.shot++;
		session.shot_frames = 0;
		if (session.shot < session.shot_count && shot_camera(session.shot_kinds[session.shot]))
			return;
		panel_open(hash ? "The pictures it needs are taken. Use these, or take more of your own." :
			"A picture could not be written.");
		return;
	}
	if (session.state == _session_more_capturing)
		panel_open(hash ? "Taken. Use these, or take more." : "The picture could not be written.");
}

/* USE THESE: back to the menus, at the profile's PICTURES */
static void session_use(
	void)
{
	text_copy(session.returning, sizeof(session.returning), session.folder);
	session.state = _session_leaving;
	session.camera_on = FALSE;
	main_goto_main_menu();
}

/* TAKE MORE */
static void session_more(
	void)
{
	session.state = _session_more;
	session.held_action = TRUE;
	session_say("TAKE MORE: walk the range and fire or press action to take a picture of your view.");
}

/* the panel's buttons pressed: A or Enter (USE THESE), X or M (TAKE MORE),
or a click on one */
static void panel_input(
	void)
{
	boolean use = FALSE;
	boolean more = FALSE;
	short controller;

	for (controller = 0; controller < MAXIMUM_GAMEPADS; controller++)
	{
		struct gamepad_state const *gamepad = input_get_gamepad_state(controller);

		use |= gamepad && gamepad->buttons[FIRST_GAMEPAD_ANALOG_BUTTON + _gamepad_analog_button_a] > 0;
		more |= gamepad && gamepad->buttons[FIRST_GAMEPAD_ANALOG_BUTTON + _gamepad_analog_button_x] > 0;
	}
	use |= input_key_is_down(_key_return) != 0;
	more |= input_key_is_down(_key_m) != 0;
	if (session.pressed == _panel_use || (use && !session.held_use))
	{
		session.pressed = NONE;
		session_use();
	}
	else if (session.pressed == _panel_more || (more && !session.held_more))
	{
		session.pressed = NONE;
		session_more();
	}
	session.held_use = use;
	session.held_more = more;
}

static void panel_text(
	long font_index,
	rectangle2d const *bounds,
	real_argb_color const *color,
	short justification,
	char const *text)
{
	rectangle2d box = *bounds;
	wchar_t wide[200];
	short index;

	for (index = 0; text[index] && index < (short)NUMBEROF(wide) - 1; index++)
		wide[index] = (wchar_t)(unsigned char)text[index];
	wide[index] = 0;
	draw_string_set_draw_mode(font_index, NONE, justification, 0, color);
	rasterizer_draw_unicode_string(&box, NULL, NULL, 0, wide);
}

static void panel_color(
	real_argb_color *color,
	real red,
	real green,
	real blue)
{
	color->alpha = 1.0f;
	color->red = red;
	color->green = green;
	color->blue = blue;
}

/* ---------- public code */

void profile_pictures_tick(
	void)
{
	downloads_tick();
	uploads_tick();
}

short profile_pictures_required(
	long profile,
	boolean *kinds)
{
	long count = port_tag_profiles_tag_count(profile);
	long tag;
	short required = 0;
	short kind;

	for (kind = 0; kind < NUMBER_OF_PROFILE_PICTURES_KINDS; kind++)
		kinds[kind] = FALSE;
	for (tag = 0; tag < count; tag++)
	{
		unsigned long group = port_tag_profiles_tag_group(profile, tag);

		if (!port_tag_profiles_tag_enabled(profile, tag))
			continue;
		if (group == 'weap')
			kinds[_profile_pictures_kind_weapons] = TRUE;
		else if (group == 'actv')
			kinds[_profile_pictures_kind_ai] = TRUE;
	}
	for (kind = 0; kind < NUMBER_OF_PROFILE_PICTURES_KINDS; kind++)
		required += kinds[kind];
	return required;
}

short profile_pictures_count(
	long profile)
{
	return record_of(profile) ? record.count : 0;
}

boolean profile_pictures_get(
	long profile,
	short index,
	char const **hash,
	boolean *chosen,
	boolean *old)
{
	char tags[TAGS_HASH_SIZE];

	if (!record_of(profile) || index < 0 || index >= record.count)
		return FALSE;
	tags_hash(profile, tags);
	*hash = record.pictures[index].hash;
	*chosen = record.pictures[index].chosen;
	*old = strcmp(record.pictures[index].tags, tags) != 0;
	return TRUE;
}

short profile_pictures_chosen_count(
	long profile)
{
	return record_of(profile) ? record_chosen_count() : 0;
}

boolean profile_pictures_choose(
	long profile,
	short index)
{
	if (!record_of(profile) || index < 0 || index >= record.count)
		return FALSE;
	if (!record.pictures[index].chosen && record_chosen_count() >= PROFILE_PICTURES_CHOSEN)
		return FALSE;
	record.pictures[index].chosen = !record.pictures[index].chosen;
	record_save();
	return TRUE;
}

short profile_pictures_delete_unchosen(
	long profile)
{
	short deleted = 0;
	short index;

	if (!record_of(profile))
		return 0;
	for (index = record.count - 1; index >= 0; index--)
	{
		char path[PICTURE_PATH_SIZE];

		if (record.pictures[index].chosen)
			continue;
		picture_path(record.pictures[index].hash, path, sizeof(path));
		DeleteFileA(path);
		memmove(&record.pictures[index], &record.pictures[index + 1],
			sizeof(record.pictures[0]) * (size_t)(record.count - index - 1));
		record.count--;
		deleted++;
	}
	if (deleted)
		record_save();
	return deleted;
}

boolean profile_pictures_uploaded(
	long profile)
{
	return record_of(profile) && record_chosen_uploaded();
}

short profile_pictures_server_count(
	long profile)
{
	return record_of(profile) ? record.server_count : 0;
}

char const *profile_pictures_server_hash(
	long profile,
	short index)
{
	if (!record_of(profile) || index < 0 || index >= record.server_count)
		return NULL;
	download_want(record.id, record.server[index]);
	return record.server[index];
}

void profile_pictures_server_set(
	char const *profile_id,
	char const *const *hashes,
	short count)
{
	short index;

	if (!record_load(profile_id))
		return;
	record.server_count = 0;
	for (index = 0; index < count && record.server_count < SERVER_PICTURES; index++)
	{
		if (hash_valid(hashes[index]))
		{
			text_copy(record.server[record.server_count++], PROFILE_PICTURE_HASH_SIZE, hashes[index]);
			download_want(profile_id, hashes[index]);
		}
	}
	record_save();
}

/* pictures given to a profile as its own, chosen and of its tags as they
are (each downloaded when not here); the server's already when uploaded */
static void record_take(
	long profile,
	char hashes[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE],
	short count,
	boolean uploaded)
{
	char tags[TAGS_HASH_SIZE];
	short index;

	if (!count || !record_of(profile))
		return;
	tags_hash(profile, tags);
	/* (in their order: the first added last, so first) */
	for (index = count - 1; index >= 0; index--)
	{
		short at;

		record_add(hashes[index], tags, FALSE);
		for (at = 0; at < record.count; at++)
		{
			if (!strcmp(record.pictures[at].hash, hashes[index]))
			{
				text_copy(record.pictures[at].tags, TAGS_HASH_SIZE, tags);
				record.pictures[at].chosen = record_chosen_count() < PROFILE_PICTURES_CHOSEN || record.pictures[at].chosen;
			}
		}
		download_want(record.id, hashes[index]);
	}
	if (uploaded)
	{
		record.uploaded_count = 0;
		for (index = 0; index < count && index < PROFILE_PICTURES_CHOSEN; index++)
			text_copy(record.uploaded[record.uploaded_count++], PROFILE_PICTURE_HASH_SIZE, hashes[index]);
	}
	/* (asked already for this set of tags: it has its pictures) */
	text_copy(record.asked, sizeof(record.asked), tags);
	record_save();
}

void profile_pictures_adopt(
	long profile,
	char const *const *hashes,
	short count)
{
	char taken[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short kept = 0;
	short index;

	for (index = 0; index < count && kept < PROFILE_PICTURES_CHOSEN; index++)
	{
		if (hash_valid(hashes[index]))
			text_copy(taken[kept++], PROFILE_PICTURE_HASH_SIZE, hashes[index]);
	}
	record_take(profile, taken, kept, TRUE);
}

void profile_pictures_copy(
	char const *from_id,
	long profile)
{
	char taken[PROFILE_PICTURES_CHOSEN][PROFILE_PICTURE_HASH_SIZE];
	short kept = 0;
	short index;

	if (!record_load(from_id) || !record.id[0])
		return;
	/* (the original's chosen; a downloaded one's, its owner's published) */
	kept = record_chosen(taken);
	for (index = 0; !kept && index < record.server_count; index++)
		text_copy(taken[kept++], PROFILE_PICTURE_HASH_SIZE, record.server[index]);
	record_take(profile, taken, kept, FALSE);
}

boolean profile_pictures_ask(
	long profile,
	char *text,
	short size)
{
	boolean kinds[NUMBER_OF_PROFILE_PICTURES_KINDS];
	short required = profile_pictures_required(profile, kinds);
	char tags[TAGS_HASH_SIZE];
	long sent = 0;
	char const *visibility = port_tag_profiles_published(profile, &sent);
	boolean any_new = FALSE;
	short index;

	if (!required || port_tag_profiles_downloaded(profile) || !visibility || !visibility[0] || !record_of(profile))
		return FALSE;
	tags_hash(profile, tags);
	if (!strcmp(record.asked, tags))
		return FALSE;
	for (index = 0; index < record.count; index++)
	{
		if (record.pictures[index].chosen && !strcmp(record.pictures[index].tags, tags))
			any_new = TRUE;
	}
	if (any_new)
		return FALSE;
	text_copy(record.asked, sizeof(record.asked), tags);
	record_save();
	if (record_chosen_count())
		snprintf(text, size, "Its tags changed since its pictures: TAKE PICTURES for new ones, or B to keep these.");
	else
		snprintf(text, size, "Pictures show players what it holds: TAKE PICTURES, or B to publish it without.");
	return TRUE;
}

void profile_pictures_menu_show(
	char const *hash)
{
	text_copy(transfer.menu_hash, sizeof(transfer.menu_hash), hash);
}

struct bitmap_data *profile_pictures_menu_picture(
	void)
{
	return transfer.menu_hash[0] ? bitmap_of(transfer.menu_hash) : NULL;
}

struct bitmap_data *profile_pictures_bitmap(
	char const *profile_id,
	char const *hash)
{
	struct bitmap_data *bitmap;
	short slot;

	if (!hash_valid(hash))
		return NULL;
	for (slot = 0; slot < BITMAP_CACHE; slot++)
	{
		if (!strcmp(bitmaps[slot].hash, hash) && bitmaps[slot].bad)
			return NULL;
	}
	bitmap = bitmap_of(hash);
	if (!bitmap && !picture_present(hash))
		download_want(profile_id, hash);
	return bitmap;
}

boolean profile_pictures_session_begin(
	long profile)
{
	if (profile < 0 || profile >= port_tag_profiles_count() || port_tag_profiles_downloaded(profile) ||
		!id_valid(port_tag_profiles_id(profile)))
	{
		return FALSE;
	}
	csmemset(&session, 0, sizeof(session));
	session.state = _session_waiting;
	session.pressed = NONE;
	text_copy(session.folder, sizeof(session.folder), port_tag_profiles_folder(profile));
	text_copy(session.id, sizeof(session.id), port_tag_profiles_id(profile));
	text_copy(session.name, sizeof(session.name), port_tag_profiles_name(profile));
	tags_hash(profile, session.tags);
	error(_error_silent, "profile pictures: taking %s's in the firing range", session.name);
	return TRUE;
}

boolean profile_pictures_session_active(
	void)
{
	return session.state != _session_none && session.state != _session_leaving && firing_range_active();
}

boolean profile_pictures_panel_shown(
	void)
{
	return session.state == _session_panel && firing_range_active();
}

boolean profile_pictures_return_take(
	char *folder,
	short size)
{
	long profile;
	short index;

	/* (the range left another way, its pause menu's: its pictures kept) */
	if (!session.returning[0] && session.entered && session.state != _session_none && !firing_range_active())
		text_copy(session.returning, sizeof(session.returning), session.folder);
	if (!session.returning[0])
		return FALSE;
	text_copy(folder, (size_t)size, session.returning);
	session.returning[0] = 0;
	session.state = _session_none;
	/* (nothing of its tags chosen yet: the shots it needs, taken now) */
	profile = port_tag_profiles_find(folder);
	if (profile != NONE && record_of(profile))
	{
		boolean kinds[NUMBER_OF_PROFILE_PICTURES_KINDS];
		short required = profile_pictures_required(profile, kinds);
		char tags[TAGS_HASH_SIZE];
		boolean any_new = FALSE;

		tags_hash(profile, tags);
		for (index = 0; index < record.count; index++)
			any_new |= record.pictures[index].chosen && !strcmp(record.pictures[index].tags, tags);
		for (index = 0; !any_new && index < session.taken_count && index < required; index++)
		{
			short at;

			for (at = 0; at < record.count; at++)
			{
				if (!strcmp(record.pictures[at].hash, session.taken[index]) && !record.pictures[at].chosen &&
					record_chosen_count() < PROFILE_PICTURES_CHOSEN)
				{
					record.pictures[at].chosen = TRUE;
				}
			}
		}
		record_save();
	}
	return TRUE;
}

struct observer_result const *profile_pictures_camera(
	void)
{
	session_update();
	return session.camera_on && session.state == _session_shooting && firing_range_active() ? &session.camera : NULL;
}

boolean profile_pictures_hiding(
	void)
{
	return firing_range_active() && (session.capturing || (session.camera_on && session.state == _session_shooting));
}

void profile_pictures_draw(
	void)
{
	long font_index;
	struct font_header *font;
	short line;
	short screen_width;
	short screen_height;
	short width;
	short height;
	short padding;
	short thumb_height;
	short thumb_width;
	short shown;
	short first;
	short index;
	rectangle2d panel;
	rectangle2d bounds;
	real_argb_color white;
	real_argb_color grey;
	real_argb_color gold;
	char text[200];

	if (!profile_pictures_panel_shown())
		return;
	panel_input();
	if (!profile_pictures_panel_shown())
		return;
	font_index = tag_loaded(FONT_GROUP_TAG, "ui\\small_ui");
	if (font_index == NONE)
		font_index = interface_get_tag_index(_interface_font_terminal);
	if (font_index == NONE)
		return;
	screen_width = (short)(render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0);
	screen_height = (short)(render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0);
	if (screen_width <= 0 || screen_height <= 0)
		return;
	font = font_definition_get(font_index);
	line = (short)(font->ascending_height + font->descending_height + font->leading_height);
	if (line <= 0)
		return;
	padding = (short)(line / 2 + 2);
	width = (short)MIN(screen_width * 8 / 10, 620);
	shown = (short)MIN(session.taken_count, SESSION_THUMBNAILS);
	thumb_width = (short)((width - padding * 2 - padding * (SESSION_THUMBNAILS - 1)) / SESSION_THUMBNAILS);
	thumb_height = (short)(thumb_width * PROFILE_PICTURE_HEIGHT / PROFILE_PICTURE_WIDTH);
	height = (short)(padding * 5 + line * 3 + thumb_height + line * 2);
	panel.x0 = (short)((screen_width - width) / 2);
	panel.x1 = (short)(panel.x0 + width);
	panel.y0 = (short)((screen_height - height) / 2);
	panel.y1 = (short)(panel.y0 + height);
	draw_quad(&panel, 0xE0000000UL);
	panel_color(&white, 1.0f, 1.0f, 1.0f);
	panel_color(&grey, 0.65f, 0.65f, 0.65f);
	panel_color(&gold, 1.0f, 0.84f, 0.35f);
	bounds.x0 = (short)(panel.x0 + padding);
	bounds.x1 = (short)(panel.x1 - padding);
	bounds.y0 = (short)(panel.y0 + padding);
	bounds.y1 = (short)(bounds.y0 + line);
	snprintf(text, sizeof(text), "PICTURES OF %s", session.name);
	panel_text(font_index, &bounds, &white, 0, text);
	bounds.y0 = bounds.y1;
	bounds.y1 = (short)(bounds.y0 + line);
	panel_text(font_index, &bounds, &grey, 0, session.said);
	bounds.y0 = bounds.y1;
	bounds.y1 = (short)(bounds.y0 + line);
	snprintf(text, sizeof(text), "%d taken here. Up to %d are chosen in the Tag Injector's PICTURES.",
		session.taken_count, PROFILE_PICTURES_CHOSEN);
	panel_text(font_index, &bounds, &grey, 0, text);
	/* (the last pictures taken) */
	first = (short)(session.taken_count - shown);
	for (index = 0; index < shown; index++)
	{
		rectangle2d thumb;
		struct bitmap_data *bitmap = bitmap_of(session.taken[first + index]);

		thumb.x0 = (short)(panel.x0 + padding + (thumb_width + padding) * index);
		thumb.x1 = (short)(thumb.x0 + thumb_width);
		thumb.y0 = (short)(bounds.y1 + padding);
		thumb.y1 = (short)(thumb.y0 + thumb_height);
		draw_quad(&thumb, 0xFF202830UL);
		if (bitmap)
			draw_bitmap_in_rect(bitmap, &thumb, NULL, NULL, 0xFFFFFFFFUL, NULL, TRUE);
	}
	/* (the buttons) */
	for (index = 0; index < NUMBER_OF_PANEL_BUTTONS; index++)
	{
		rectangle2d button;
		short button_width = (short)((width - padding * 3) / 2);

		button.x0 = (short)(panel.x0 + padding + (button_width + padding) * index);
		button.x1 = (short)(button.x0 + button_width);
		button.y0 = (short)(panel.y1 - padding - line * 2);
		button.y1 = (short)(panel.y1 - padding);
		draw_quad(&button, 0xFF283848UL);
		session.buttons[index] = button;
		bounds = button;
		bounds.y0 = (short)(button.y0 + line / 2);
		bounds.y1 = (short)(bounds.y0 + line);
		panel_text(font_index, &bounds, index == _panel_use ? &gold : &white, 2,
			index == _panel_use ? "USE THESE  (A / ENTER)" : "TAKE MORE  (X / M)");
	}
	session.drawn_at = system_milliseconds();
}

void profile_pictures_player_control(
	long unit_index,
	struct unit_control_data *control)
{
	boolean action;
	struct unit_datum *unit;
	short slot;

	if (!firing_range_active() || session.state == _session_none || session.state == _session_leaving ||
		local_player_get_player_index(0) == NONE ||
		player_get(local_player_get_player_index(0))->unit_index != unit_index)
	{
		return;
	}
	/* (the player unarmed while pictures are taken: its weapons, the
	range's starting ones, let go; nothing is picked up, players.c's
	player_examine_nearby_item) */
	unit = unit_get(unit_index);
	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
	{
		if (unit->unit.weapon_object_indices[slot] != NONE)
		{
			unit_delete_all_weapons(unit_index);
			break;
		}
	}
	csmemset(unit->unit.grenade_counts, 0, sizeof(unit->unit.grenade_counts));
	/* (fire or action: either takes a picture) */
	action = TEST_FLAG(control->control_flags, _unit_control_action_bit) != 0 || control->primary_trigger > 0.0f;
	/* (TAKE MORE: action or fire takes the view, and is not the range's) */
	if (session.state == _session_more)
	{
		if (action && !session.held_action)
		{
			session.state = _session_more_capturing;
			capture_begin();
		}
		session.held_action = action;
		control->control_flags &= (word)~(FLAG(_unit_control_action_bit) | FLAG(_unit_control_throw_grenade_bit));
		control->primary_trigger = 0.0f;
		control->grenade_index = NONE;
		return;
	}
	/* (the shots, and the panel: the player stands) */
	control->control_flags = 0;
	control->throttle.i = control->throttle.j = control->throttle.k = 0.0f;
	control->primary_trigger = 0.0f;
	control->grenade_index = NONE;
	session.held_action = action;
}

boolean profile_pictures_click(
	short x,
	short y)
{
	short screen_x;
	short index;

	if (!profile_pictures_panel_shown() || system_milliseconds() - session.drawn_at > 500)
		return FALSE;
	/* (the 640x480 screen's, in the wider screen drawn: its middle) */
	screen_x = (short)(x + halo_screen_ui_offset_current());
	for (index = 0; index < NUMBER_OF_PANEL_BUTTONS; index++)
	{
		rectangle2d const *button = &session.buttons[index];

		if (screen_x >= button->x0 && screen_x < button->x1 && y >= button->y0 && y < button->y1)
		{
			session.pressed = index;
			return TRUE;
		}
	}
	/* (a click on the panel elsewhere: taken, nothing done) */
	return TRUE;
}

int profile_pictures_capture_wanted(
	void)
{
	/* (the first present may show what was over the screen: the second) */
	return session.capturing && firing_range_active() && ++session.capture_frames >= 2;
}

void profile_pictures_capture_take(
	unsigned char const *pixels,
	unsigned long width,
	unsigned long height,
	unsigned long pitch,
	int bgra)
{
	unsigned char *rgb;
	unsigned char *png;
	unsigned long crop_width, crop_height, left, top;
	long png_size;
	long x, y;
	char hash[PROFILE_PICTURE_HASH_SIZE];
	boolean written = FALSE;

	if (!session.capturing)
		return;
	session.capturing = FALSE;
	if (!pixels || !width || !height)
	{
		session_captured(NULL);
		return;
	}
	/* (the middle, 16 by 9) */
	crop_width = width;
	crop_height = width * PROFILE_PICTURE_HEIGHT / PROFILE_PICTURE_WIDTH;
	if (crop_height > height)
	{
		crop_height = height;
		crop_width = height * PROFILE_PICTURE_WIDTH / PROFILE_PICTURE_HEIGHT;
	}
	left = (width - crop_width) / 2;
	top = (height - crop_height) / 2;
	rgb = (unsigned char *)malloc(PROFILE_PICTURE_WIDTH * PROFILE_PICTURE_HEIGHT * 4);
	if (!rgb)
	{
		session_captured(NULL);
		return;
	}
	for (y = 0; y < PROFILE_PICTURE_HEIGHT; y++)
	{
		unsigned long y0 = top + (unsigned long)y * crop_height / PROFILE_PICTURE_HEIGHT;
		unsigned long y1 = MAX(y0 + 1, top + (unsigned long)(y + 1) * crop_height / PROFILE_PICTURE_HEIGHT);

		for (x = 0; x < PROFILE_PICTURE_WIDTH; x++)
		{
			unsigned long x0 = left + (unsigned long)x * crop_width / PROFILE_PICTURE_WIDTH;
			unsigned long x1 = MAX(x0 + 1, left + (unsigned long)(x + 1) * crop_width / PROFILE_PICTURE_WIDTH);
			unsigned long sums[3] = { 0, 0, 0 };
			unsigned long count = (x1 - x0) * (y1 - y0);
			unsigned long sx, sy;
			unsigned char *out = rgb + ((unsigned long)y * PROFILE_PICTURE_WIDTH + (unsigned long)x) * 4;

			for (sy = y0; sy < y1; sy++)
			{
				unsigned char const *texel = pixels + sy * pitch + x0 * 4;

				for (sx = x0; sx < x1; sx++, texel += 4)
				{
					sums[0] += texel[0];
					sums[1] += texel[1];
					sums[2] += texel[2];
				}
			}
			out[0] = (unsigned char)((bgra ? sums[2] : sums[0]) / count);
			out[1] = (unsigned char)(sums[1] / count);
			out[2] = (unsigned char)((bgra ? sums[0] : sums[2]) / count);
			out[3] = 255;
		}
	}
	png = png_make(rgb, PROFILE_PICTURE_WIDTH, PROFILE_PICTURE_HEIGHT, &png_size);
	free(rgb);
	if (png)
	{
		written = picture_write(png, png_size, hash);
		free(png);
	}
	if (written && record_load(session.id))
	{
		record_add(hash, session.tags, FALSE);
		record_save();
		error(_error_silent, "profile pictures: %s taken of %s (%ld bytes, from a %lux%lu frame)", hash, session.name,
			png_size, width, height);
	}
	session_captured(written ? hash : NULL);
}
