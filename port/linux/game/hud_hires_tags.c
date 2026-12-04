/*
HUD_HIRES_TAGS.C

The bitmaps the high-res HUD's textures stand for (port/linux/src/hud_hires.c),
found in each map's tags as it loads (scenario_tags_load): every map holds
its own copy of the HUD's bitmap groups.

A bitmap's pixels are loaded into the texture cache's memory at its
base_address (xbox_texture_cache.c), which it keeps until its cache block is
reused (when cache_block_index and base_address are cleared). The texture
cache of the platform layer uploads the pixels at an address whenever they
are written there, and asks hud_hires_asset_at which bitmap they are: a block
reused for another bitmap, or a map unloaded, is a write, which asks again.

A texture drawn for only some of a bitmap's sprites (hud_msg_icons_sm's
buttons) does not stand for its bitmap: the game draws those sprites from a
placeholder (hud_hires_sprite_bitmap), a bitmap of the same size and format,
so the same coordinates, made when first needed and deleted with the map;
the texture cache draws the texture for it (hud_hires_placeholder_texture).
When the texture cannot be drawn, the sprites are drawn from their bitmap.
*/

#include "cseries.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_group_lookup.h"
#include "bitmaps/bitmaps.h"
#include "rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.h"
#include "tag_files/tag_groups.h"
#include "scenario/scenario_definitions.h"
#include "ae_buttons_tags.h" /* AE hook */
#include "game/players.h"
#include "game/game.h"
#include "interface/hud.h"
#include "interface/hud_definitions.h"
#include "rasterizer/rasterizer.h"
#include "text/draw_string.h"
#include "hud_button_layout.h"
#include "controller_glyphs.h"
#include "ae_split_layout.h" /* AE hook */
#include "keyboard_glyphs.h"
#include "scenario/scenario_definitions.h"
#include "cache/texture_cache.h"
boolean game_engine_showing_postgame(void); /* port: source/game/game_engine.c */

/* the platform layer's (port/linux/src) */
void platform_log(char const *format, ...);
unsigned long config_changes(void);
int config_boolean(char const *name);
char const *config_string(char const *name);
long hud_hires_asset_count(void);
char const *hud_hires_asset_tag(long asset);
long hud_hires_asset_bitmap(long asset);
long hud_hires_asset_fits(long asset, long width, long height);
void hud_hires_map_loaded(const long *assets, long count);
void hud_hires_map_unloaded(void);
unsigned long hud_hires_asset_sprites(long asset);
int hud_hires_sprites_drawable(long asset, unsigned long address, unsigned long level0_size);
void hud_hires_register_placeholder(long asset, unsigned long const *texture);
int hud_hires_asset_custom_edition(long asset);
int hud_hires_asset_ce_only(long asset);
int hud_hires_asset_applies(long asset, int gameplay);
long hud_hires_ce_stock_count_get(void);
long hud_hires_ce_stock_find(char const *tag, long bitmap);
char const *hud_hires_ce_stock_tag(long index);
long hud_hires_ce_stock_bitmap(long index);
int hud_hires_ce_stock_matches(long index, unsigned long address, long width, long height, unsigned long size);
/* (custom_edition_cache.c) */
boolean custom_edition_cache_stock_tag(long tag_index);
boolean custom_edition_cache_tags_loaded(void);

void hud_hires_tags_loaded(long scenario_index);
void hud_hires_tags_unloaded(void);
long hud_hires_asset_at(unsigned long address, long width, long height);
struct bitmap_data const *hud_hires_sprite_bitmap(struct bitmap_data const *bitmap, short sequence_index);
boolean network_replay_viewing(void);

/* ---------- constants */

enum
{
	MAXIMUM_HIRES_BITMAPS = 128,
	MAXIMUM_HIRES_SPRITE_BITMAPS = 8,
};

/* ---------- globals */

static struct
{
	struct bitmap_data *bitmap;
	long asset;
} hires_bitmaps[MAXIMUM_HIRES_BITMAPS];
static long hires_bitmap_count = 0;

/* Sheets without redraws: retain their original lettering and sprite layout. */
static struct { struct bitmap_data *bitmap; long kind; } upscale_bitmaps[16];
static long upscale_bitmap_count;

/* the bitmaps some of whose sprites have a texture, with their placeholder,
and whether the texture can be drawn for the pixels at checked_address
(checked again when the texture cache loads them elsewhere, or the settings
change) */
static struct
{
	struct bitmap_data *bitmap;
	long asset;
	struct bitmap_data *placeholder;
	boolean placeholder_failed;
	unsigned long checked_address;
	unsigned long checked_at;
	boolean drawable;
} hires_sprite_bitmaps[MAXIMUM_HIRES_SPRITE_BITMAPS];
static long hires_sprite_bitmap_count = 0;
/* the map loaded is the main menu's (hud_hires_sprite_bitmap) */
static boolean hud_hires_main_menu_loaded = FALSE;

/* Original Xbox controller faces, shared with the menu redraws. */
static struct
{
	struct bitmap_data *bitmap;
	long asset;
	boolean attempted;
} hud_buttons[14];
static short hud_buttons_style;

/* a replay's button prompts (hud_hires_prompt_draw): the port's own bitmaps,
ui\hud\buttons\prompt_*, which no map has */
static char const *const hud_prompt_names[] = {
	"a", "b", "x", "y", "black", "white", "dpad_horizontal", "back", "start", "stick_right_press",
	"stick_left_press", "stick_left", "stick_right", "dpad_up", "dpad_down"
};
static struct
{
	struct bitmap_data *bitmap;
	long asset;
	boolean attempted;
} hud_prompts[NUMBEROF(hud_prompt_names)];

static void hud_buttons_forget(void)
{
	long index;
	for (index = 0; index < (long)NUMBEROF(hud_prompts); index++)
	{
		if (hud_prompts[index].bitmap)
		{
			hud_hires_register_placeholder(hud_prompts[index].asset, NULL);
			bitmap_delete(hud_prompts[index].bitmap);
		}
	}
	csmemset(hud_prompts, 0, sizeof(hud_prompts));
	for (index = 0; index < 14; index++)
	{
		if (hud_buttons[index].bitmap)
		{
			hud_hires_register_placeholder(hud_buttons[index].asset, NULL);
			bitmap_delete(hud_buttons[index].bitmap);
		}
	}
	csmemset(hud_buttons, 0, sizeof(hud_buttons));
}

/* ---------- private code */

static void hud_hires_sprite_bitmaps_forget(
	void)
{
	long index;

	for (index = 0; index < hires_sprite_bitmap_count; index++)
	{
		if (hires_sprite_bitmaps[index].placeholder)
		{
			hud_hires_register_placeholder(hires_sprite_bitmaps[index].asset, NULL);
			bitmap_delete(hires_sprite_bitmaps[index].placeholder);
		}
	}
	hires_sprite_bitmap_count = 0;
	hud_buttons_forget();
	controller_glyphs_dispose();
	keyboard_glyphs_dispose();

	return;
}

/* ---------- public code */

void hud_hires_tags_loaded(
	long scenario_index)
{
	long asset_count = hud_hires_asset_count();
	long asset;
	long missing = 0;
	boolean main_menu = scenario_definition_get(scenario_index)->type == _scenario_type_main_menu;

	hud_hires_main_menu_loaded = main_menu;

	hires_bitmap_count = 0;
	hud_hires_sprite_bitmaps_forget();
	ae_buttons_tags_loaded(); /* AE hook */
	upscale_bitmap_count = 0;
	{
		static struct { char const *tag; short first, last; } const sheets[] = {
			{ "ui\\hud\\bitmaps\\combined\\hud_unit_backgrounds", 8, 12 },
			{ "ui\\hud\\bitmaps\\combined\\hud_reticle_warnings", 0, 0 },
			{ "ui\\hud\\bitmaps\\combined\\hud_msg_icons", 0, 3 },
			{ "ui\\hud\\bitmaps\\hud_msg_icons_sm", 0, 1 }
		};
		long sheet;
		short index;

		for (sheet = 0; sheet < NUMBEROF(sheets); sheet++)
		{
			long group = tag_loaded(BITMAP_GROUP_TAG, sheets[sheet].tag);

			if (group == NONE)
				continue;
			for (index = sheets[sheet].first; index <= sheets[sheet].last; index++)
			{
				struct bitmap_data *bitmap = bitmap_group_try_and_get_bitmap(group, index);

				if (bitmap && upscale_bitmap_count < NUMBEROF(upscale_bitmaps))
				{
					upscale_bitmaps[upscale_bitmap_count].bitmap = bitmap;
					upscale_bitmaps[upscale_bitmap_count++].kind = sheet == 0 ?
						(index == 9 || index == 10 ? 3 : 2) : 1;
				}
			}
		}
	}
	for (asset = 0; asset < asset_count && hires_bitmap_count < MAXIMUM_HIRES_BITMAPS; asset++)
	{
		long group_index = tag_loaded(BITMAP_GROUP_TAG, hud_hires_asset_tag(asset));
		struct bitmap_data *bitmap = group_index == NONE ? NULL :
			bitmap_group_try_and_get_bitmap(group_index, (short)hud_hires_asset_bitmap(asset));

		/* (a port's button art drawn twice, for the Switch's menus with their A and B swapped and without: the one
		right where this map draws it, the menus'; the message icons, in a game's text and its carnage report's,
		both, chosen as each is drawn: hud_hires_sprite_bitmap) */
		if (!hud_hires_asset_sprites(asset) && !hud_hires_asset_applies(asset, FALSE))
			continue;

		if (!bitmap)
		{
			/* (the main menu's map has only some of the HUD) */
			missing++;
		}
		else if (!hud_hires_asset_fits(asset, bitmap->width, bitmap->height))
		{
			platform_log("high-res hud: %s bitmap %ld is %dx%d here, which its texture does not fit",
				hud_hires_asset_tag(asset), hud_hires_asset_bitmap(asset), bitmap->width, bitmap->height);
		}
		else if (hud_hires_asset_sprites(asset))
		{
			if (hires_sprite_bitmap_count < MAXIMUM_HIRES_SPRITE_BITMAPS)
			{
				csmemset(&hires_sprite_bitmaps[hires_sprite_bitmap_count], 0, sizeof(hires_sprite_bitmaps[0]));
				hires_sprite_bitmaps[hires_sprite_bitmap_count].bitmap = bitmap;
				hires_sprite_bitmaps[hires_sprite_bitmap_count].asset = asset;
				hires_sprite_bitmap_count++;
			}
		}
		else
		{
			hires_bitmaps[hires_bitmap_count].bitmap = bitmap;
			hires_bitmaps[hires_bitmap_count].asset = asset;
			hires_bitmap_count++;
		}
	}
	platform_log("high-res hud: %ld of %ld bitmaps in this map, %ld for some of their sprites (%ld not in it)",
		hires_bitmap_count + hires_sprite_bitmap_count, asset_count, hires_sprite_bitmap_count, missing);
	/* (their PNGs decoded now, ahead of the HUD's first frame: not the main
	menu's, which draws no HUD; the sprites' textures are decoded when first
	drawn) */
	if (scenario_definition_get(scenario_index)->type != _scenario_type_main_menu)
	{
		long assets[MAXIMUM_HIRES_BITMAPS];
		long index;

		for (index = 0; index < hires_bitmap_count; index++)
			assets[index] = hires_bitmaps[index].asset;
		hud_hires_map_loaded(assets, hires_bitmap_count);
	}

	return;
}

void hud_hires_tags_unloaded(
	void)
{
	hires_bitmap_count = 0;
	hud_hires_map_unloaded();
	upscale_bitmap_count = 0;
	hud_hires_sprite_bitmaps_forget();
	ae_buttons_tags_unloaded(); /* AE hook */

	return;
}

struct bitmap_data const *hud_hires_sprite_bitmap(
	struct bitmap_data const *bitmap,
	short sequence_index)
{
	/* (the message icons by where they are drawn: a game's text by its buttons' places, the menus', the carnage
	report's and a replay's as the menus' buttons are: game_engine_showing_postgame, network_replay_playing;
	xinput_sdl.c swaps them there too) */
	boolean gameplay = !hud_hires_main_menu_loaded && !game_engine_showing_postgame() && !network_replay_viewing();
	long index;

	{ struct bitmap_data const *ae_sprite = ae_buttons_sprite_bitmap(bitmap, sequence_index); if (ae_sprite) return ae_sprite; } /* AE hook */
	for (index = 0; index < hires_sprite_bitmap_count; index++)
	{
		struct bitmap_data *sprite_bitmap = hires_sprite_bitmaps[index].bitmap;

		if (sprite_bitmap != bitmap ||
			sequence_index < 0 ||
			sequence_index >= 32 ||
			!(hud_hires_asset_sprites(hires_sprite_bitmaps[index].asset) & (1UL << sequence_index)) ||
			!hud_hires_asset_applies(hires_sprite_bitmaps[index].asset, gameplay))
		{
			continue;
		}
		/* (checked on its pixels in the texture cache, once they are loaded) */
		if (sprite_bitmap->cache_block_index == NONE || !sprite_bitmap->base_address)
			break;
		if (hires_sprite_bitmaps[index].checked_address != (unsigned long)sprite_bitmap->base_address ||
			hires_sprite_bitmaps[index].checked_at != config_changes())
		{
			hires_sprite_bitmaps[index].checked_address = (unsigned long)sprite_bitmap->base_address;
			hires_sprite_bitmaps[index].checked_at = config_changes();
			hires_sprite_bitmaps[index].drawable = hud_hires_sprites_drawable(
				hires_sprite_bitmaps[index].asset,
				(unsigned long)sprite_bitmap->base_address,
				(unsigned long)bitmap_mipmap_get_pixel_data_size(sprite_bitmap, 0)) != 0;
		}
		if (hires_sprite_bitmaps[index].drawable &&
			!hires_sprite_bitmaps[index].placeholder &&
			!hires_sprite_bitmaps[index].placeholder_failed)
		{
			struct bitmap_data *placeholder = bitmap_2d_new(
				sprite_bitmap->width,
				sprite_bitmap->height,
				0,
				sprite_bitmap->format);

			if (placeholder && !rasterizer_bitmap_new(placeholder))
			{
				bitmap_delete(placeholder);
				placeholder = NULL;
			}
			if (placeholder)
			{
				hud_hires_register_placeholder(
					hires_sprite_bitmaps[index].asset,
					(unsigned long const *)xbox_pointer(placeholder->hardware_format));
			}
			else
			{
				platform_log("high-res hud: no placeholder for %s's sprites: drawn as they are",
					hud_hires_asset_tag(hires_sprite_bitmaps[index].asset));
				hires_sprite_bitmaps[index].placeholder_failed = TRUE;
			}
			hires_sprite_bitmaps[index].placeholder = placeholder;
		}
		if (hires_sprite_bitmaps[index].drawable && hires_sprite_bitmaps[index].placeholder)
			return hires_sprite_bitmaps[index].placeholder;
		break;
	}

	return bitmap;
}

long hud_hires_asset_at(
	unsigned long address,
	long width,
	long height)
{
	long index;

	for (index = 0; index < hires_bitmap_count; index++)
	{
		struct bitmap_data *bitmap = hires_bitmaps[index].bitmap;

		if (bitmap->cache_block_index != NONE &&
			(unsigned long)bitmap->base_address == address &&
			bitmap->width == width &&
			bitmap->height == height)
		{
			return hires_bitmaps[index].asset;
		}
	}

	return NONE;
}

long hud_hires_upscale_at(unsigned long address, long width, long height)
{
	long index;

	for (index = 0; index < upscale_bitmap_count; index++)
	{
		struct bitmap_data const *bitmap = upscale_bitmaps[index].bitmap;

		if (bitmap->cache_block_index != NONE && (unsigned long)bitmap->base_address == address &&
			bitmap->width == width && bitmap->height == height)
			return upscale_bitmaps[index].kind;
	}
	return FALSE;
}

/* Match the controller entry itself: weapon icons may reuse its sequence.
 * Draw the existing Xbox menu faces with straight alpha, independently of
 * the messaging sheet and its tint. Disabling the HUD keeps the map's art. */
int ae_buttons_playstation_now(void); /* (port/linux/src/ae_buttons.h) */

/* why the last hud_hires_button_draw drew nothing (a debug log's; "" when it drew) */
static char const *hud_button_why = "";

static boolean hud_button_not(char const *why)
{
	hud_button_why = why;
	return FALSE;
}

char const *hud_hires_button_why(void)
{
	return hud_button_why;
}

/* (hud_hires_button_picture's ask: the picture and its part found, not drawn) */
static struct
{
	boolean wanted;
	struct bitmap_data const *bitmap;
	real_rectangle2d clip;
} hud_button_picture;

static boolean hud_button_picture_found(struct bitmap_data const *bitmap, real u0, real v0, real u1, real v1)
{
	hud_button_picture.bitmap = bitmap;
	hud_button_picture.clip.x0 = u0;
	hud_button_picture.clip.y0 = v0;
	hud_button_picture.clip.x1 = u1;
	hud_button_picture.clip.y1 = v1;
	hud_button_why = "";
	return TRUE;
}

boolean hud_hires_button_draw(struct icon_hud_element_definition const *icon,
	rectangle2d *cursor, pixel32 color)
{
	static char const *names[] = {
		"ui\\shell\\bitmaps\\a_butn", "ui\\shell\\bitmaps\\b_butn",
		"ui\\shell\\bitmaps\\x_butn", "ui\\shell\\bitmaps\\y_butn",
		"ui\\shell\\bitmaps\\black_butn", "ui\\shell\\bitmaps\\white_butn"};
	static char const *classic_names[] = {
		"ui\\hud\\buttons\\classic_a", "ui\\hud\\buttons\\classic_b",
		"ui\\hud\\buttons\\classic_x", "ui\\hud\\buttons\\classic_y",
		"ui\\hud\\buttons\\classic_black", "ui\\hud\\buttons\\classic_white"};
	static char const *gem_names[] = {
		"ui\\hud\\buttons\\gem_a", "ui\\hud\\buttons\\gem_b",
		"ui\\hud\\buttons\\gem_x", "ui\\hud\\buttons\\gem_y",
		"ui\\shell\\bitmaps\\black_butn", "ui\\shell\\bitmaps\\white_butn"};
	struct icon_hud_element_definition const *buttons;
	struct rasterizer_dynamic_screen_geometry_parameters parameters;
	struct dynamic_screen_vertex vertices[4];
	struct bitmap_data *bitmap;
	real viewport, scale, x, y, width, height, u, v;
	short advance;
	long index, asset;
	short i;
	short style, slot;

	if (!config_boolean("display.high_res_hud") || !hud_globals)
		return hud_button_not("no high-res HUD or HUD globals");
	buttons = xbox_pointer(hud_globals->messaging.button_icons.address);
	if (!buttons) return hud_button_not("no button icons");
	for (index = 0; index < 18 && index < hud_globals->messaging.button_icons.count; index++)
		if (icon == buttons + index) break;
	if (index >= 18 || index >= hud_globals->messaging.button_icons.count)
		return hud_button_not("not one of the HUD globals' button icons");
	slot = index < 6 ? (short)index : hud_button_control_slot((short)index,
		icon->frame_rate > 0 ? game_time_get() / icon->frame_rate : 0);
	if (slot < 0) return hud_button_not("no slot");
	/* (a PlayStation pad, the face buttons: its whole icon, cross circle square triangle, sized and placed as the
	faces are; only MCC maps ask (ae_mcc_prompt_button): elsewhere the maps' sheets are drawn PlayStation's) */
	if (ae_buttons_playstation_now())
	{
		struct bitmap_data const *whole = index < 4 ? ae_buttons_playstation_whole_bitmap(names[index]) : NULL;

		if (!whole) return hud_button_not("no PlayStation picture for it");
		if (hud_button_picture.wanted)
			return hud_button_picture_found(whole, 12.0f / 256.0f, 32.0f / 256.0f, 148.0f / 256.0f, 168.0f / 256.0f);
		viewport = ae_split_layout_hud_small() ? 0.75f : 1.0f; /* AE hook */
		/* (the circle is 136 of the picture's 256 pixels from (12, 32): 21 units across, the faces' width) */
		width = height = 21.0f * viewport;
		x = cursor->x0 + 4.0f * viewport;
		y = draw_unicode_string_capital_middle(cursor, L"") - height * 0.5f;
		csmemset(&parameters, 0, sizeof(parameters));
		parameters.map[0] = (struct bitmap_data *)whole;
		parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
		parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
		parameters.framebuffer_blend_function = 0;
		if (icon->flags & 2) color = icon->color;
		for (i = 0; i < 4; i++)
		{
			boolean right = ((i + 1) & 2) != 0, bottom = i > 1;

			vertices[i].position.x = x + (right ? width : 0.0f);
			vertices[i].position.y = y + (bottom ? height : 0.0f);
			vertices[i].texture_coordinates.x = (right ? 148.0f : 12.0f) / 256.0f;
			vertices[i].texture_coordinates.y = (bottom ? 168.0f : 32.0f) / 256.0f;
			vertices[i].color = (color & 0xFF000000UL) | 0xFFFFFFUL;
		}
		rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
		cursor->x0 = (short)(cursor->x0 + 24.0f * viewport);
		hud_button_why = "";
		return TRUE;
	}
	style = (!strcmp(config_string("display.hud_button_style"), "dark_gems") || !strcmp(config_string("display.hud_button_style"), "menu_gems")) ? 2 :
		!strcmp(config_string("display.hud_button_style"), "gems");
	if (style != hud_buttons_style)
	{
		hud_buttons_forget();
		hud_buttons_style = style;
	}
	if (!hud_buttons[slot].attempted)
	{
		hud_buttons[slot].attempted = TRUE;
		for (asset = 0; asset < hud_hires_asset_count(); asset++)
		{
			if (strcmp(hud_hires_asset_tag(asset), slot >= 6 ? hud_button_control_name(slot) : style == 0 ? classic_names[slot] :
				style == 1 ? gem_names[slot] : names[slot])) continue;
			/* (a game's prompt: the buttons by where they sit) */
			if (!hud_hires_asset_applies(asset, TRUE)) continue;
			bitmap = bitmap_2d_new(slot >= 6 ? 64 : 32, slot >= 6 ? 64 : 32, 0, 11);
			if (!bitmap) break;
			if (!rasterizer_bitmap_new(bitmap))
			{
				bitmap_delete(bitmap);
				break;
			}
			hud_hires_register_placeholder(asset, (unsigned long const *)xbox_pointer(bitmap->hardware_format));
			hud_buttons[slot].asset = asset;
			hud_buttons[slot].bitmap = bitmap;
			break;
		}
	}
	bitmap = hud_buttons[slot].bitmap;
	if (!bitmap) return hud_button_not("no AE art (placeholder) for it");
	if (hud_button_picture.wanted)
		return slot >= 6 ? hud_button_picture_found(bitmap, 0.0f, 0.0f, (slot < 8 ? 50.0f : 36.0f) / 64.0f,
			(slot < 8 ? 35.0f : 40.0f) / 64.0f) : hud_button_picture_found(bitmap, 0.0f, 0.0f, 21.0f / 32.0f, 26.0f / 32.0f);
	viewport = ae_split_layout_hud_small() ? 0.75f : 1.0f; /* AE hook */
	scale = viewport;
	/* Account for the text renderer's leading inset on the following run. */
	x = cursor->x0 + 4.0f * viewport;
	y = draw_unicode_string_capital_middle(cursor, L"") + 13.0f * viewport;
	width = 21.0f * scale;
	height = 26.0f * scale;
	advance = (short)(cursor->x0 + (index < 4 ? 22.0f : 20.0f) * viewport);
	y -= height;
	hud_button_face_bounds(style, (short)index, &x, &y, &width, &height);
	u = 21.0f / 32.0f;
	v = 26.0f / 32.0f;
	if (slot >= 6)
	{
		width = (slot < 8 ? 44.0f : 32.0f) * scale;
		height = (slot < 8 ? 33.0f : 34.0f) * scale;
		x = cursor->x0 + 4.0f * viewport;
		y = draw_unicode_string_capital_middle(cursor, L"") - height * 0.5f;
		u = (slot < 8 ? 50.0f : 36.0f) / 64.0f;
		v = (slot < 8 ? 35.0f : 40.0f) / 64.0f;
		advance = (short)(cursor->x0 + width + viewport);
		hud_button_control_bounds(slot, &x, &y, &width, &height);
	}
	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map[0] = bitmap;
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	/* Stick/trigger art uses the original HUD blend, with premultiplied edges. */
	parameters.framebuffer_blend_function = slot >= 6 ? 7 : 0;
	/* Keep the icon's authored opacity, as the low-resolution path does.
	 * The embedded artwork supplies RGB; prompt text may be translucent. */
	if (icon->flags & 2) color = icon->color;
	for (i = 0; i < 4; i++)
	{
		boolean right = ((i + 1) & 2) != 0, bottom = i > 1;
		vertices[i].position.x = x + (right ? width : 0.0f);
		vertices[i].position.y = y + (bottom ? height : 0.0f);
		vertices[i].texture_coordinates.x = right ? u : 0.0f;
		vertices[i].texture_coordinates.y = bottom ? v : 0.0f;
		vertices[i].color = slot >= 6 ? color : (color & 0xFF000000UL) | 0xFFFFFFUL;
	}
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
	cursor->x0 = advance;
	hud_button_why = "";
	return TRUE;
}

struct bitmap_data const *hud_hires_button_picture(struct icon_hud_element_definition const *icon,
	real_rectangle2d *clip)
{
	rectangle2d cursor = { 0 };
	boolean found;

	hud_button_picture.wanted = TRUE;
	hud_button_picture.bitmap = NULL;
	found = hud_hires_button_draw(icon, &cursor, 0);
	hud_button_picture.wanted = FALSE;
	if (!found || !hud_button_picture.bitmap)
		return NULL;
	*clip = hud_button_picture.clip;
	return hud_button_picture.bitmap;
}

/* port: a replay's button prompt (port/linux/game/network_replay_playback.c):
the picture of `name` (prompt_<name>: a, b, x, y, black, white,
dpad_horizontal, back, start, stick_right_press), Kenney's of the port's
controller, the A and B as the menus' are (a replay swaps them as the menus
do: xinput_sdl.c), drawn in the square of `size` at x, y (its top left), or,
when not draw, only looked for; whether there is one. Its texture stands for
a bitmap of the port's own, made as first needed and deleted with the map,
and a change of display.xbox_buttons or controls.nintendo_menu_buttons
shows from the next map, as the menus' pictures do */
boolean hud_hires_prompt_draw(char const *name, real x, real y, real size, pixel32 color, boolean draw)
{
	struct rasterizer_dynamic_screen_geometry_parameters parameters;
	struct dynamic_screen_vertex vertices[4];
	char tag[64];
	long index;
	long asset;
	short i;

	for (index = 0; index < (long)NUMBEROF(hud_prompt_names); index++)
	{
		if (!strcmp(name, hud_prompt_names[index]))
			break;
	}
	if (index >= (long)NUMBEROF(hud_prompt_names))
		return FALSE;
	if (!hud_prompts[index].attempted)
	{
		hud_prompts[index].attempted = TRUE;
		snprintf(tag, sizeof(tag), "ui\\hud\\buttons\\prompt_%s", name);
		for (asset = 0; asset < hud_hires_asset_count(); asset++)
		{
			struct bitmap_data *bitmap;

			if (strcmp(hud_hires_asset_tag(asset), tag) || !hud_hires_asset_applies(asset, FALSE))
				continue;
			bitmap = bitmap_2d_new(64, 64, 0, 11);
			if (!bitmap)
				break;
			if (!rasterizer_bitmap_new(bitmap))
			{
				bitmap_delete(bitmap);
				break;
			}
			hud_hires_register_placeholder(asset, (unsigned int const *)xbox_pointer(bitmap->hardware_format));
			hud_prompts[index].asset = asset;
			hud_prompts[index].bitmap = bitmap;
			break;
		}
	}
	if (!hud_prompts[index].bitmap)
		return FALSE;
	if (!draw)
		return TRUE;
	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map[0] = hud_prompts[index].bitmap;
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	parameters.framebuffer_blend_function = 0;
	for (i = 0; i < 4; i++)
	{
		boolean right = ((i + 1) & 2) != 0, bottom = i > 1;
		vertices[i].position.x = x + (right ? size : 0.0f);
		vertices[i].position.y = y + (bottom ? size : 0.0f);
		vertices[i].texture_coordinates.x = right ? 1.0f : 0.0f;
		vertices[i].texture_coordinates.y = bottom ? 1.0f : 0.0f;
		vertices[i].color = (color & 0xFF000000UL) | 0xFFFFFFUL;
	}
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
	return TRUE;
}

/* a Custom Edition map's crosshair sheets' replacements (hud_weapon.c asks): this build plays Custom Edition maps
through its map families, with no Custom Edition tags of the copy's loader loaded (port/linux/game/cev/), so the
bitmap stands as it is */
struct bitmap_data const *hud_hires_crosshair_bitmap(struct bitmap_data const *bitmap,
	short sequence_index,
	short frame_index)
{
	(void)sequence_index;
	(void)frame_index;

	return bitmap;
}
