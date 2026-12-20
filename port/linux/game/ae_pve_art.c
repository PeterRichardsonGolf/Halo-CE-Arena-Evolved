/* ae_pve_art.c: ae_pve_art.h. */

#include <string.h>

#include "cseries.h"
#include "halo_firefight.h"
#include "../src/ae_draw.h"
#include "ae_hooks.h"
#include "ae_pve_art.h"

enum
{
	EMBLEMS = 6,
	TOUR_SHIELDS = 11,
	INSIGNIA = 42,
	PLATES = FIREFIGHT_NAMEPLATE_COUNT
};

static struct
{
	int rank[2][INSIGNIA];
	/* each rank picture's width over its height once cropped to its ink */
	float aspect[2][INSIGNIA];
	struct { struct firefight_emblem_info key; int image; int used; } emblem[EMBLEMS];
	int emblem_next;
	struct { unsigned int accent; int image; int made; } plate[PLATES];
	/* a nameplate being made into pixels: its buffer (NULL when none is) */
	unsigned int *capture;
} art;

/* (static buffers: a game file's free() is the engine's, which only frees what the engine allocated) */
static unsigned char rgba_buffer[AE_PVE_ART_PLATE_W * AE_PVE_ART_PLATE_H * 4];
static unsigned int pixel_buffer[AE_PVE_ART_PLATE_W * AE_PVE_ART_PLATE_H];
static unsigned int crop_buffer[AE_PVE_ART_SIDE * AE_PVE_ART_SIDE];

static int image_of_pixels(unsigned int const *argb, int width, int height)
{
	int each;

	if (width * height > AE_PVE_ART_PLATE_W * AE_PVE_ART_PLATE_H)
		return 0;
	for (each = 0; each < width * height; each++)
		ae_pve_art_to_rgba(argb[each], rgba_buffer + each * 4);
	return ae_draw_image_load(rgba_buffer, width, height);
}

int ae_pve_xp_page_owns_card(void)
{
	return ae_menus_active() ? 1 : 0;
}

int ae_pve_art_plate_quad(short x0, short y0, short x1, short y1, unsigned int argb)
{
	short x, y;

	if (!art.capture)
		return 0;
	if (x0 < 0)
		x0 = 0;
	if (y0 < 0)
		y0 = 0;
	if (x1 > AE_PVE_ART_PLATE_W)
		x1 = AE_PVE_ART_PLATE_W;
	if (y1 > AE_PVE_ART_PLATE_H)
		y1 = AE_PVE_ART_PLATE_H;
	for (y = y0; y < y1; y++)
		for (x = x0; x < x1; x++)
			art.capture[y * AE_PVE_ART_PLATE_W + x] = ae_pve_art_over(art.capture[y * AE_PVE_ART_PLATE_W + x], argb);
	return 1;
}

int ae_pve_art_rank_image(int kind, int index)
{
	unsigned int *pixels = pixel_buffer;
	int count = kind == 0 ? INSIGNIA : TOUR_SHIELDS;

	if ((kind != 0 && kind != 1) || index < 0 || index >= count)
		return 0;
	if (art.rank[kind][index] > 0 && ae_draw_image_live(art.rank[kind][index]))
		return art.rank[kind][index];
	art.rank[kind][index] = -1;
	if (ae_pve_art_rank_pixels(kind, index, pixels))
	{
		/* (cropped to the picture's ink, so that it fills the box it is drawn in) */
		int x0 = AE_PVE_ART_SIDE, y0 = AE_PVE_ART_SIDE, x1 = -1, y1 = -1, x, y, w, h;

		for (y = 0; y < AE_PVE_ART_SIDE; y++)
			for (x = 0; x < AE_PVE_ART_SIDE; x++)
				if ((pixels[y * AE_PVE_ART_SIDE + x] >> 24) > 8)
				{
					x0 = x < x0 ? x : x0;
					x1 = x > x1 ? x : x1;
					y0 = y < y0 ? y : y0;
					y1 = y > y1 ? y : y1;
				}
		if (x1 >= x0 && y1 >= y0)
		{
			w = x1 - x0 + 1;
			h = y1 - y0 + 1;
			for (y = 0; y < h; y++)
				for (x = 0; x < w; x++)
					crop_buffer[y * w + x] = pixels[(y0 + y) * AE_PVE_ART_SIDE + x0 + x];
			art.rank[kind][index] = image_of_pixels(crop_buffer, w, h);
			art.aspect[kind][index] = (float)w / (float)h;
		}
	}
	return art.rank[kind][index] > 0 ? art.rank[kind][index] : 0;
}

void ae_pve_art_draw_rank(int kind, int index, float x, float y, float width, float height, int bottom, float alpha)
{
	int image = ae_pve_art_rank_image(kind, index);
	float aspect, w = width, h = height;
	unsigned int a = (unsigned int)(255.0f * (alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha) + 0.5f);

	if (!image)
		return;
	aspect = art.aspect[kind][index] > 0.0f ? art.aspect[kind][index] : 1.0f;
	/* (kept in proportion inside the box, left aligned, at its top or bottom) */
	if (w / h > aspect)
		w = h * aspect;
	else
		h = w / aspect;
	ae_draw_image(image, x, bottom ? y + height - h : y, w, h, 0xFFFFFF00u | a);
}

int ae_pve_art_emblem_image(struct firefight_emblem_info const *emblem)
{
	unsigned int *pixels = pixel_buffer;
	int each, image;

	if (!emblem || emblem->foreground < 0)
		return 0;
	for (each = 0; each < EMBLEMS; each++)
		if (art.emblem[each].used && !memcmp(&art.emblem[each].key, emblem, sizeof(*emblem)) && ae_draw_image_live(art.emblem[each].image))
			return art.emblem[each].image;
	image = ae_pve_art_emblem_pixels(emblem, pixels) ? image_of_pixels(pixels, AE_PVE_ART_SIDE, AE_PVE_ART_SIDE) : 0;
	if (!image)
		return 0;
	each = art.emblem_next;
	art.emblem_next = (art.emblem_next + 1) % EMBLEMS;
	if (art.emblem[each].used)
		ae_draw_image_release(art.emblem[each].image);
	art.emblem[each].key = *emblem;
	art.emblem[each].image = image;
	art.emblem[each].used = 1;
	return image;
}

int ae_pve_art_plate_image(int theme, unsigned int accent)
{
	unsigned int *pixels = pixel_buffer;

	if (theme < 0 || theme >= PLATES)
		theme = 0;
	if (art.plate[theme].made && art.plate[theme].accent == accent && art.plate[theme].image > 0 && ae_draw_image_live(art.plate[theme].image))
		return art.plate[theme].image;
	memset(pixels, 0, sizeof(pixel_buffer));
	art.capture = pixels;
	firefight_draw_mcc_nameplate(0, 0, AE_PVE_ART_PLATE_W, AE_PVE_ART_PLATE_H, (short)theme, accent, 1.0f);
	art.capture = NULL;
	if (art.plate[theme].image > 0)
		ae_draw_image_release(art.plate[theme].image);
	art.plate[theme].image = image_of_pixels(pixels, AE_PVE_ART_PLATE_W, AE_PVE_ART_PLATE_H);
	art.plate[theme].accent = accent;
	art.plate[theme].made = 1;
	return art.plate[theme].image;
}

void ae_pve_art_forget(void)
{
	int kind, index;

	for (kind = 0; kind < 2; kind++)
		for (index = 0; index < INSIGNIA; index++)
		{
			if (art.rank[kind][index] > 0)
				ae_draw_image_release(art.rank[kind][index]);
			art.rank[kind][index] = 0;
			art.aspect[kind][index] = 0.0f;
		}
	for (index = 0; index < EMBLEMS; index++)
	{
		if (art.emblem[index].used)
			ae_draw_image_release(art.emblem[index].image);
		art.emblem[index].used = 0;
	}
	for (index = 0; index < PLATES; index++)
	{
		if (art.plate[index].image > 0)
			ae_draw_image_release(art.plate[index].image);
		memset(&art.plate[index], 0, sizeof(art.plate[index]));
	}
}
