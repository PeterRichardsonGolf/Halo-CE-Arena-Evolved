/*
XBOX_TEXTURES.C

Xbox texture decoding and the OpenGL texture cache.

An Xbox texture is a Direct3D header - Common, Data (physical address),
Lock, Format and Size - over texels in guest memory. Power-of-two textures
are swizzled (Morton order, one level after another); textures with a Size
field are linear, with a pitch, and are addressed with texel coordinates.
The port also uses Size for bounded CE non-power-of-two DXT textures;
these retain normalized coordinates and tightly packed compressed blocks.
DXT textures are stored as plain 4x4 blocks. Everything except DXT is
converted to 32-bit BGRA on upload (BC7, a Custom Edition map's, decoded).

A cached texture stays valid until any page it was read from is written;
memory_watch.c detects that by write-protecting the pages.
*/

#include "xgpu.h"
#include "hud_hires.h"
#include "menu_files.h"
#include "text_hires.h"
#include "ae_buttons.h" /* AE hook */
#include "port_config.h"
#include "ae_pack_textures.h" /* AE hook */
#include "mcc_texture_bridge.h"
#include "modern_shadows.h"
#include "../game/cache_file_formats.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#ifdef HALO_GLES
#define GL_BGRA GL_RGBA
#endif
#include <stdlib.h>
#include <string.h>

#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83f1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83f2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83f3
#endif

/* ---------- formats */

enum texel_kind
{
	_texel_unknown,
	_texel_a8r8g8b8, _texel_x8r8g8b8, _texel_r5g6b5, _texel_a1r5g5b5, _texel_x1r5g5b5, _texel_a4r4g4b4,
	_texel_l8, _texel_al8, _texel_a8, _texel_a8l8, _texel_p8, _texel_g8b8, _texel_r8b8, _texel_r6g5b5,
	_texel_l16, _texel_v16u16, _texel_a8b8g8r8, _texel_b8g8r8a8, _texel_r8g8b8a8, _texel_r5g5b5a1,
	_texel_r4g4b4a4, _texel_yuy2, _texel_uyvy, _texel_d24s8, _texel_d16,
	_texel_dxt1, _texel_dxt3, _texel_dxt5, _texel_bc7,
};

struct format_information
{
	unsigned char kind;
	unsigned char bytes; /* per texel; per 4x4 block for DXT and BC7 */
	unsigned char linear;
};

static const struct format_information format_table[0x43] =
{
	[0x00] = { _texel_l8, 1, 0 },
	[0x01] = { _texel_al8, 1, 0 },
	[0x02] = { _texel_a1r5g5b5, 2, 0 },
	[0x03] = { _texel_x1r5g5b5, 2, 0 },
	[0x04] = { _texel_a4r4g4b4, 2, 0 },
	[0x05] = { _texel_r5g6b5, 2, 0 },
	[0x06] = { _texel_a8r8g8b8, 4, 0 },
	[0x07] = { _texel_x8r8g8b8, 4, 0 },
	[0x0b] = { _texel_p8, 1, 0 },
	[0x0c] = { _texel_dxt1, 8, 0 },
	[0x0e] = { _texel_dxt3, 16, 0 },
	[0x0f] = { _texel_dxt5, 16, 0 },
	[0x10] = { _texel_a1r5g5b5, 2, 1 },
	[0x11] = { _texel_r5g6b5, 2, 1 },
	[0x12] = { _texel_a8r8g8b8, 4, 1 },
	[0x13] = { _texel_l8, 1, 1 },
	[0x16] = { _texel_r8b8, 2, 1 },
	[0x17] = { _texel_g8b8, 2, 1 },
	[0x19] = { _texel_a8, 1, 0 },
	[0x1a] = { _texel_a8l8, 2, 0 },
	[0x1b] = { _texel_al8, 1, 1 },
	[0x1c] = { _texel_x1r5g5b5, 2, 1 },
	[0x1d] = { _texel_a4r4g4b4, 2, 1 },
	[0x1e] = { _texel_x8r8g8b8, 4, 1 },
	[0x1f] = { _texel_a8, 1, 1 },
	[0x20] = { _texel_a8l8, 2, 1 },
	[0x24] = { _texel_yuy2, 2, 1 },
	[0x25] = { _texel_uyvy, 2, 1 },
	[0x27] = { _texel_r6g5b5, 2, 0 },
	[0x28] = { _texel_g8b8, 2, 0 },
	[0x29] = { _texel_r8b8, 2, 0 },
	[0x2a] = { _texel_d24s8, 4, 0 },
	[0x2b] = { _texel_d24s8, 4, 0 },
	[0x2c] = { _texel_d16, 2, 0 },
	[0x2d] = { _texel_d16, 2, 0 },
	[0x2e] = { _texel_d24s8, 4, 1 },
	[0x2f] = { _texel_d24s8, 4, 1 },
	[0x30] = { _texel_d16, 2, 1 },
	[0x31] = { _texel_d16, 2, 1 },
	[0x32] = { _texel_l16, 2, 0 },
	[0x33] = { _texel_v16u16, 4, 0 },
	[0x35] = { _texel_l16, 2, 1 },
	[0x36] = { _texel_v16u16, 4, 1 },
	[0x37] = { _texel_r6g5b5, 2, 1 },
	[0x38] = { _texel_r5g5b5a1, 2, 0 },
	[0x39] = { _texel_r4g4b4a4, 2, 0 },
	[0x3a] = { _texel_a8b8g8r8, 4, 0 },
	[0x3b] = { _texel_b8g8r8a8, 4, 0 },
	[0x3c] = { _texel_r8g8b8a8, 4, 0 },
	[0x3d] = { _texel_r5g5b5a1, 2, 1 },
	[0x3e] = { _texel_r4g4b4a4, 2, 1 },
	[0x3f] = { _texel_a8b8g8r8, 4, 1 },
	[0x40] = { _texel_b8g8r8a8, 4, 1 },
	[0x41] = { _texel_r8g8b8a8, 4, 1 },
	[D3DFMT_PORT_BC7] = { _texel_bc7, 16, 0 },
};

/* whether the format is one of format_table's */
static BOOL format_known(DWORD format)
{
	return format < sizeof(format_table) / sizeof(format_table[0]) && format_table[format].kind != _texel_unknown;
}

static struct format_information format_information(DWORD format)
{
	struct format_information unknown = { _texel_a8r8g8b8, 4, 0 };

	if (format_known(format))
		return format_table[format];
	return unknown;
}

static BOOL kind_compressed(unsigned char kind)
{
	return kind == _texel_dxt1 || kind == _texel_dxt3 || kind == _texel_dxt5 || kind == _texel_bc7;
}

/* ---------- geometry of a texture in memory */

static unsigned long floor_log2(unsigned long value)
{
	unsigned long result = 0;

	while (value > 1)
	{
		value >>= 1;
		result++;
	}
	return result;
}

static unsigned long level_dimension(unsigned long base, unsigned long level)
{
	unsigned long value = base >> level;

	return value ? value : 1;
}

void xgpu_texture_describe(DWORD format_word, DWORD size_word, struct xgpu_texture_description *description)
{
	struct format_information information;

	memset(description, 0, sizeof(*description));
	description->format = (format_word & D3DFORMAT_FORMAT_MASK) >> D3DFORMAT_FORMAT_SHIFT;
	information = format_information(description->format);
	description->cube_map = (format_word & D3DFORMAT_CUBEMAP) != 0;
	description->compressed = kind_compressed(information.kind);
	if (size_word)
	{
		description->width = (size_word & D3DSIZE_WIDTH_MASK) + 1;
		description->height = ((size_word & D3DSIZE_HEIGHT_MASK) >> D3DSIZE_HEIGHT_SHIFT) + 1;
		description->depth = 1;
		description->levels = 1;
		description->pitch = (((size_word & D3DSIZE_PITCH_MASK) >> D3DSIZE_PITCH_SHIFT) + 1) * D3DTEXTURE_PITCH_ALIGNMENT;
		/* port: a compressed texture is never linear on an Xbox (it has no
		linear DXT formats), so a Size word on one only gives the true sides
		of a Custom Edition bitmap that is not a power of two; it is addressed
		with normalized coordinates like any compressed texture */
		description->linear = !description->compressed;
		if (description->compressed)
			description->levels = (format_word & D3DFORMAT_MIPMAP_MASK) >> D3DFORMAT_MIPMAP_SHIFT;
	}
	else
	{
		description->width = 1UL << ((format_word & D3DFORMAT_USIZE_MASK) >> D3DFORMAT_USIZE_SHIFT);
		description->height = 1UL << ((format_word & D3DFORMAT_VSIZE_MASK) >> D3DFORMAT_VSIZE_SHIFT);
		description->depth = 1UL << ((format_word & D3DFORMAT_PSIZE_MASK) >> D3DFORMAT_PSIZE_SHIFT);
		description->levels = (format_word & D3DFORMAT_MIPMAP_MASK) >> D3DFORMAT_MIPMAP_SHIFT;
		if (!description->levels)
			description->levels = 1;
		description->linear = information.linear;
		description->pitch = description->width * information.bytes;
	}
	if ((format_word & D3DFORMAT_DIMENSION_MASK) >> D3DFORMAT_DIMENSION_SHIFT != 3)
		description->depth = 1;
}

static unsigned long level_bytes(const struct xgpu_texture_description *description, unsigned long level)
{
	struct format_information information = format_information(description->format);
	unsigned long width = level_dimension(description->width, level);
	unsigned long height = level_dimension(description->height, level);
	unsigned long depth = level_dimension(description->depth, level);

	if (description->compressed)
		return ((width + 3) / 4) * ((height + 3) / 4) * information.bytes * depth;
	if (description->linear)
		return description->pitch * height;
	return width * height * depth * information.bytes;
}

unsigned long xgpu_texture_level_offset(const struct xgpu_texture_description *description, unsigned long level)
{
	unsigned long offset = 0;
	unsigned long index;

	for (index = 0; index < level && index < description->levels; index++)
		offset += level_bytes(description, index);
	return offset;
}

unsigned long xgpu_texture_face_size(const struct xgpu_texture_description *description)
{
	unsigned long size = xgpu_texture_level_offset(description, description->levels);

	if (description->cube_map)
		size = (size + D3DTEXTURE_CUBEFACE_ALIGNMENT - 1) & ~(unsigned long)(D3DTEXTURE_CUBEFACE_ALIGNMENT - 1);
	return size;
}

/* whether the size is one D3DDevice_GetDeviceCaps allows (d3d8_gl.c): up
to 4096 by 4096, and 512 each way for a volume */
static BOOL texture_size_supported(const struct xgpu_texture_description *description)
{
	if (description->depth > 1)
		return description->width <= 512 && description->height <= 512 && description->depth <= 512;
	return description->width <= 4096 && description->height <= 4096;
}

unsigned long xgpu_texture_level_pitch(const struct xgpu_texture_description *description, unsigned long level)
{
	struct format_information information = format_information(description->format);

	if (description->linear)
		return description->pitch;
	if (description->compressed)
		return ((level_dimension(description->width, level) + 3) / 4) * information.bytes;
	return level_dimension(description->width, level) * information.bytes;
}

/* ---------- swizzling */

struct swizzle_masks
{
	unsigned long x, y, z;
};

static struct swizzle_masks swizzle_masks(unsigned long width, unsigned long height, unsigned long depth)
{
	struct swizzle_masks masks = { 0, 0, 0 };
	unsigned long bit = 1, mask_bit = 1;
	BOOL done;

	/* bits of x, y and z alternate until each dimension runs out */
	do
	{
		done = TRUE;
		if (bit < width)
		{
			masks.x |= mask_bit;
			mask_bit <<= 1;
			done = FALSE;
		}
		if (bit < height)
		{
			masks.y |= mask_bit;
			mask_bit <<= 1;
			done = FALSE;
		}
		if (bit < depth)
		{
			masks.z |= mask_bit;
			mask_bit <<= 1;
			done = FALSE;
		}
		bit <<= 1;
	} while (!done);
	return masks;
}

static unsigned long spread(unsigned long mask, unsigned long value)
{
	unsigned long result = 0, bit = 1;

	while (value && bit)
	{
		if (mask & bit)
		{
			if (value & 1)
				result |= bit;
			value >>= 1;
		}
		bit <<= 1;
	}
	return result;
}

/* ---------- texel conversion */

static unsigned long expand5(unsigned long v) { return (v << 3) | (v >> 2); }
static unsigned long expand6(unsigned long v) { return (v << 2) | (v >> 4); }
static unsigned long expand4(unsigned long v) { return v * 0x11; }

static unsigned long argb(unsigned long a, unsigned long r, unsigned long g, unsigned long b)
{
	return (a << 24) | (r << 16) | (g << 8) | b;
}

static unsigned char clamp_byte(long value)
{
	return (unsigned char)(value < 0 ? 0 : value > 255 ? 255 : value);
}

static unsigned long yuv_to_argb(long y, long u, long v)
{
	long c = y - 16, d = u - 128, e = v - 128;

	return argb(255, clamp_byte((298 * c + 409 * e + 128) >> 8),
		clamp_byte((298 * c - 100 * d - 208 * e + 128) >> 8),
		clamp_byte((298 * c + 516 * d + 128) >> 8));
}

/* a texel's 16 and 32 bits, read only for the kinds that have them (the last
texel of a 1-byte texture read 3 bytes past it) */
#define TEXEL16(source) ((unsigned long)(source)[0] | ((unsigned long)(source)[1] << 8))
#define TEXEL32(source) (TEXEL16(source) | ((unsigned long)(source)[2] << 16) | ((unsigned long)(source)[3] << 24))

static unsigned long convert_texel(unsigned char kind, const unsigned char *source, const D3DCOLOR *palette,
	unsigned long x, const unsigned char *row)
{
	switch (kind)
	{
	case _texel_a8r8g8b8: return TEXEL32(source);
	case _texel_x8r8g8b8: return TEXEL32(source) | 0xff000000UL;
	case _texel_r5g6b5: return argb(255, expand5(TEXEL16(source) >> 11), expand6((TEXEL16(source) >> 5) & 0x3f), expand5(TEXEL16(source) & 0x1f));
	case _texel_a1r5g5b5: return argb((TEXEL16(source) & 0x8000) ? 255 : 0, expand5((TEXEL16(source) >> 10) & 0x1f), expand5((TEXEL16(source) >> 5) & 0x1f), expand5(TEXEL16(source) & 0x1f));
	case _texel_x1r5g5b5: return argb(255, expand5((TEXEL16(source) >> 10) & 0x1f), expand5((TEXEL16(source) >> 5) & 0x1f), expand5(TEXEL16(source) & 0x1f));
	case _texel_a4r4g4b4: return argb(expand4(TEXEL16(source) >> 12), expand4((TEXEL16(source) >> 8) & 0xf), expand4((TEXEL16(source) >> 4) & 0xf), expand4(TEXEL16(source) & 0xf));
	case _texel_l8: return argb(255, source[0], source[0], source[0]);
	case _texel_al8: return argb(source[0], source[0], source[0], source[0]);
	case _texel_a8: return argb(source[0], 255, 255, 255);
	case _texel_a8l8: return argb(source[1], source[0], source[0], source[0]);
	case _texel_p8: return palette ? palette[source[0]] : argb(255, source[0], source[0], source[0]);
	/* V8U8 shares this format: U (the low byte) reads as red, V as green */
	case _texel_g8b8: return argb(255, source[0], source[1], 0);
	case _texel_r8b8: return argb(255, source[1], 0, source[0]);
	case _texel_r6g5b5: return argb(255, expand6(TEXEL16(source) >> 10), expand5((TEXEL16(source) >> 5) & 0x1f), expand5(TEXEL16(source) & 0x1f));
	case _texel_l16: return argb(255, source[1], source[1], source[1]);
	case _texel_v16u16: return argb(255, source[1], source[3], 0);
	case _texel_a8b8g8r8: return argb(source[3], source[0], source[1], source[2]);
	case _texel_b8g8r8a8: return argb(source[0], source[1], source[2], source[3]);
	case _texel_r8g8b8a8: return argb(source[0], source[3], source[2], source[1]);
	case _texel_r5g5b5a1: return argb((TEXEL16(source) & 1) ? 255 : 0, expand5(TEXEL16(source) >> 11), expand5((TEXEL16(source) >> 6) & 0x1f), expand5((TEXEL16(source) >> 1) & 0x1f));
	case _texel_r4g4b4a4: return argb(expand4(TEXEL16(source) & 0xf), expand4(TEXEL16(source) >> 12), expand4((TEXEL16(source) >> 8) & 0xf), expand4((TEXEL16(source) >> 4) & 0xf));
	case _texel_yuy2:
	{
		const unsigned char *pair = row + (x & ~1UL) * 2;

		return yuv_to_argb(pair[(x & 1) ? 2 : 0], pair[1], pair[3]);
	}
	case _texel_uyvy:
	{
		const unsigned char *pair = row + (x & ~1UL) * 2;

		return yuv_to_argb(pair[(x & 1) ? 3 : 1], pair[0], pair[2]);
	}
	case _texel_d24s8: return argb(255, source[3], source[3], source[3]);
	case _texel_d16: return argb(255, source[1], source[1], source[1]);
	default: return TEXEL32(source);
	}
}

/* one level (or 3D slice set) of an uncompressed texture into BGRA; FALSE
when out of memory */
static BOOL decode_level(const struct xgpu_texture_description *description, unsigned long level,
	const unsigned char *source, const D3DCOLOR *palette, unsigned long *destination)
{
	struct format_information information = format_information(description->format);
	unsigned long width = level_dimension(description->width, level);
	unsigned long height = level_dimension(description->height, level);
	unsigned long depth = level_dimension(description->depth, level);
	unsigned long x, y, z;

	if (description->linear || description->pc_layout)
	{
		/* (a linear texture's rows are its pitch apart; Halo PC's, a level's
		width, a linear one's too) */
		unsigned long pitch = description->linear && !description->pc_layout ? description->pitch :
			width * information.bytes;
		/* only the texels a row's pitch holds: a Size word whose pitch is
		narrower than its width (a map's bitmap) read past the texture's
		pitch * height bytes; the rest of such a row is black (a YUV texel
		reads its pair's four bytes) */
		unsigned long row_texels = information.bytes ? pitch / information.bytes : 0;

		if (information.kind == _texel_yuy2 || information.kind == _texel_uyvy)
			row_texels &= ~1UL;
		for (z = 0; z < depth; z++)
		for (y = 0; y < height; y++)
		{
			const unsigned char *row = source + (z * height + y) * pitch;

			for (x = 0; x < width; x++)
				destination[(z * height + y) * width + x] = x < row_texels ?
					convert_texel(information.kind, row + x * information.bytes, palette, x, row) : 0;
		}
		return TRUE;
	}
	{
		struct swizzle_masks masks = swizzle_masks(width, height, depth);
		unsigned long *x_offsets = malloc(width * sizeof(unsigned long));

		if (!x_offsets)
			return FALSE;
		for (x = 0; x < width; x++)
			x_offsets[x] = spread(masks.x, x);
		/* The low four address bits describe a 4 by 4 tile of a 2D texture. Read all
		   four rows together while its sixteen texels are in cache. */
		if (depth == 1 && !(width & 3) && !(height & 3) &&
			(information.kind == _texel_a8r8g8b8 || information.kind == _texel_x8r8g8b8 ||
			 information.kind == _texel_a8l8))
		{
			for (y = 0; y < height; y += 4)
			{
				unsigned long y_offset = spread(masks.y, y);
				for (x = 0; x < width; x += 4)
				{
					const unsigned char *tile = source + (x_offsets[x] | y_offset) * information.bytes;
					unsigned long *top = destination + y * width + x;
					unsigned long i;

					for (i = 0; i < 4; i++)
					{
						const unsigned char *pair = tile + ((i & 1) * 2 + (i >> 1) * 8) * information.bytes;
						unsigned long *row = top + i * width;
						if (information.kind == _texel_a8l8)
						{
							unsigned long j;
							for (j = 0; j < 4; j++)
							{
								const unsigned char *texel = pair + (j & 1) * 2 + (j >> 1) * 8;
								row[j] = argb(texel[1], texel[0], texel[0], texel[0]);
							}
						}
						else
						{
							unsigned long alpha = information.kind == _texel_x8r8g8b8 ? 0xff000000UL : 0;
							row[0] = TEXEL32(pair) | alpha;
							row[1] = TEXEL32(pair + 4) | alpha;
							row[2] = TEXEL32(pair + 16) | alpha;
							row[3] = TEXEL32(pair + 20) | alpha;
						}
					}
				}
			}
			free(x_offsets);
			return TRUE;
		}
		for (z = 0; z < depth; z++)
		{
			unsigned long z_offset = spread(masks.z, z);

			for (y = 0; y < height; y++)
			{
				unsigned long y_offset = spread(masks.y, y) | z_offset;
				unsigned long *row = destination + (z * height + y) * width;

				/* port: the commonest kinds a row at a time, without
				convert_texel's switch for each texel (the same texels: a
				level start's palettized and 32-bit textures were 3 ms
				each to convert) */
				if (information.kind == _texel_p8 && palette)
				{
					for (x = 0; x < width; x++)
						row[x] = palette[source[x_offsets[x] | y_offset]];
				}
				else if (information.kind == _texel_a8r8g8b8 || information.kind == _texel_x8r8g8b8)
				{
					unsigned long or_mask = information.kind == _texel_x8r8g8b8 ? 0xff000000UL : 0;

					for (x = 0; x < width; x++)
						row[x] = TEXEL32(source + (x_offsets[x] | y_offset) * 4) | or_mask;
				}
				else
				{
					for (x = 0; x < width; x++)
					{
						const unsigned char *texel = source + (x_offsets[x] | y_offset) * information.bytes;

						row[x] = convert_texel(information.kind, texel, palette, x, texel);
					}
				}
			}
		}
		free(x_offsets);
	}
	return TRUE;
}

/* ---------- the texels that show (xgpu_texture_shown_columns) */

/* port: the columns of an Xbox texture's first level that show in its texels
x0 to x1, y0 to y1 (a sprite's cell): alpha over a quarter (a Halo PC HUD
meter's shape is its color: its red), the first and one past the last.
FALSE where it cannot tell (an unknown, compressed, palettized, cube or
volume texture, or pixels outside contiguous memory) or nothing shows. For the HUD
(hud_draw.c's hud_meter_element_bounds), whose bitmaps' cells can have a
clear margin */
int xgpu_texture_shown_columns(const void *header, long x0, long y0, long x1, long y1, long *first, long *last)
{
	const DWORD *resource = (const DWORD *)header;
	struct xgpu_texture_description description;
	struct format_information information;
	struct swizzle_masks masks;
	const unsigned char *source;
	unsigned long size;
	BOOL pc_meter;
	long x, y;
	long shown_first = -1, shown_last = -1;

	if (!resource || !resource[1])
		return 0;
	xgpu_texture_describe(resource[3], resource[4], &description);
	description.pc_layout = (resource[0] & D3DCOMMON_PORT_PC_LAYOUT) != 0;
	pc_meter = (resource[0] & D3DCOMMON_PORT_PC_METER) != 0;
	information = format_information(description.format);
	if (!format_known(description.format) || description.compressed || description.cube_map ||
		description.depth != 1 || description.format == 0x0b || !information.bytes)
	{
		return 0;
	}
	x0 = x0 < 0 ? 0 : x0;
	y0 = y0 < 0 ? 0 : y0;
	x1 = x1 > (long)description.width ? (long)description.width : x1;
	y1 = y1 > (long)description.height ? (long)description.height : y1;
	if (x1 <= x0 || y1 <= y0)
		return 0;
	size = description.levels > 1 ? xgpu_texture_level_offset(&description, 1) : xgpu_texture_face_size(&description);
#ifdef HALO_64BIT
	source = (const unsigned char *)xbox_pointer((unsigned int)resource[1] | PLATFORM_CONTIGUOUS_BASE);
#else
	source = (const unsigned char *)PLATFORM_PHYSICAL_TO_VIRTUAL(resource[1]);
#endif
	if (!size || !platform_is_contiguous(source) || !platform_is_contiguous(source + size - 1))
		return 0;
	masks = swizzle_masks(description.width, description.height, 1);
	for (y = y0; y < y1; y++)
	{
		const unsigned char *row = source + (unsigned long)y *
			(description.linear ? description.pitch : description.width * information.bytes);

		for (x = x0; x < x1; x++)
		{
			const unsigned char *texel = description.linear || description.pc_layout ?
				row + (unsigned long)x * information.bytes :
				source + (spread(masks.x, (unsigned long)x) | spread(masks.y, (unsigned long)y)) * information.bytes;
			unsigned long color = convert_texel(information.kind, texel, NULL, (unsigned long)x,
				description.linear || description.pc_layout ? row : texel);
			unsigned long shape = pc_meter ? (color >> 16) & 0xff : color >> 24;

			if (shape > 64)
			{
				if (shown_first < 0 || x < shown_first)
					shown_first = x;	/* (a later row can start further left) */
				if (x + 1 > shown_last)
					shown_last = x + 1;
			}
		}
	}
	if (shown_first < 0)
		return 0;
	*first = shown_first;
	*last = shown_last;
	return 1;
}

/* ---------- BC7 decoding, for Custom Edition maps' bitmaps in MCC's
high-quality compression (D3DFMT_PORT_BC7), decoded on every driver: the
format, BPTC, is not one every GL the port runs on has (ES 3.0, GL 3.3) */

/* each mode's subsets, partition bits, rotation bits, index selection bits,
color and alpha bits, endpoint and shared p-bits, and index bits (primary,
secondary) */
static const struct
{
	unsigned char subsets, partition_bits, rotation_bits, selection_bits, color_bits, alpha_bits,
		endpoint_pbits, shared_pbits, index_bits, secondary_index_bits;
} bc7_modes[8] =
{
	{ 3, 4, 0, 0, 4, 0, 1, 0, 3, 0 },
	{ 2, 6, 0, 0, 6, 0, 0, 1, 3, 0 },
	{ 3, 6, 0, 0, 5, 0, 0, 0, 2, 0 },
	{ 2, 6, 0, 0, 7, 0, 1, 0, 2, 0 },
	{ 1, 0, 2, 1, 5, 6, 0, 0, 2, 3 },
	{ 1, 0, 2, 0, 7, 8, 0, 0, 2, 2 },
	{ 1, 0, 0, 0, 7, 7, 1, 0, 4, 0 },
	{ 2, 6, 0, 0, 5, 5, 1, 0, 2, 0 },
};

/* the two-subset partitions, a bit a texel set for those of the second */
static const unsigned short bc7_partitions2[64] =
{
	0xcccc, 0x8888, 0xeeee, 0xecc8, 0xc880, 0xfeec, 0xfec8, 0xec80,
	0xc800, 0xffec, 0xfe80, 0xe800, 0xffe8, 0xff00, 0xfff0, 0xf000,
	0xf710, 0x008e, 0x7100, 0x08ce, 0x008c, 0x7310, 0x3100, 0x8cce,
	0x088c, 0x3110, 0x6666, 0x366c, 0x17e8, 0x0ff0, 0x718e, 0x399c,
	0xaaaa, 0xf0f0, 0x5a5a, 0x33cc, 0x3c3c, 0x55aa, 0x9696, 0xa55a,
	0x73ce, 0x13c8, 0x324c, 0x3bdc, 0x6996, 0xc33c, 0x9966, 0x0660,
	0x0272, 0x04e4, 0x4e40, 0x2720, 0xc936, 0x936c, 0x39c6, 0x639c,
	0x9336, 0x9cc6, 0x817e, 0xe718, 0xccf0, 0x0fcc, 0x7744, 0xee22,
};

/* the three-subset partitions, two bits a texel (the first texel lowest) */
static const unsigned long bc7_partitions3[64] =
{
	0xaa685050, 0x6a5a5040, 0x5a5a4200, 0x5450a0a8, 0xa5a50000, 0xa0a05050, 0x5555a0a0, 0x5a5a5050,
	0xaa550000, 0xaa555500, 0xaaaa5500, 0x90909090, 0x94949494, 0xa4a4a4a4, 0xa9a59450, 0x2a0a4250,
	0xa5945040, 0x0a425054, 0xa5a5a500, 0x55a0a0a0, 0xa8a85454, 0x6a6a4040, 0xa4a45000, 0x1a1a0500,
	0x0050a4a4, 0xaaa59090, 0x14696914, 0x69691400, 0xa08585a0, 0xaa821414, 0x50a4a450, 0x6a5a0200,
	0xa9a58000, 0x5090a0a8, 0xa8a09050, 0x24242424, 0x00aa5500, 0x24924924, 0x24499224, 0x50a50a50,
	0x500aa550, 0xaaaa4444, 0x66660000, 0xa5a0a5a0, 0x50a050a0, 0x69286928, 0x44aaaa44, 0x66666600,
	0xaa444444, 0x54a854a8, 0x95809580, 0x96969600, 0xa85454a8, 0x80959580, 0xaa141414, 0x96960000,
	0xaaaa1414, 0xa05050a0, 0xa0a5a5a0, 0x96000000, 0x40804080, 0xa9a8a9a8, 0xaaaaaa44, 0x2a4a5254,
};

/* the texel of each subset past the first whose index is a bit short */
static const unsigned char bc7_anchors2[64] =
{
	15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
	15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2,
	15, 15, 6, 8, 2, 8, 15, 15, 2, 8, 2, 2, 2, 15, 15, 6,
	6, 2, 6, 8, 15, 15, 2, 2, 15, 15, 15, 15, 15, 2, 2, 15,
};
static const unsigned char bc7_anchors3[2][64] =
{
	{
		3, 3, 15, 15, 8, 3, 15, 15, 8, 8, 6, 6, 6, 5, 3, 3,
		3, 3, 8, 15, 3, 3, 6, 10, 5, 8, 8, 6, 8, 5, 15, 15,
		8, 15, 3, 5, 6, 10, 8, 15, 15, 3, 15, 5, 15, 15, 15, 15,
		3, 15, 5, 5, 5, 8, 5, 10, 5, 10, 8, 13, 15, 12, 3, 3,
	},
	{
		15, 8, 8, 3, 15, 15, 3, 8, 15, 15, 15, 15, 15, 15, 15, 8,
		15, 8, 15, 3, 15, 8, 15, 8, 3, 15, 6, 10, 15, 15, 10, 8,
		15, 3, 15, 10, 10, 8, 9, 10, 6, 15, 8, 15, 3, 6, 6, 8,
		15, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 3, 15, 15, 8,
	},
};

static const unsigned char bc7_weights2[4] = { 0, 21, 43, 64 };
static const unsigned char bc7_weights3[8] = { 0, 9, 18, 27, 37, 46, 55, 64 };
static const unsigned char bc7_weights4[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };

/* the next `count` bits of a block, its lowest first */
static unsigned long bc7_bits(const unsigned char *block, unsigned long *position, unsigned long count)
{
	unsigned long value = 0, bit;

	for (bit = 0; bit < count; bit++, (*position)++)
		value |= (unsigned long)((block[*position >> 3] >> (*position & 7)) & 1) << bit;
	return value;
}

static unsigned long bc7_interpolate(unsigned long e0, unsigned long e1, unsigned long index, unsigned long bits)
{
	unsigned long weight = bits == 2 ? bc7_weights2[index] : bits == 3 ? bc7_weights3[index] : bc7_weights4[index];

	return (e0 * (64 - weight) + e1 * weight + 32) >> 6;
}

/* one 4x4 block's texels, as 32-bit ARGB words (a reserved mode's are
transparent black) */
static void bc7_decode_block(const unsigned char *block, unsigned long texels[16])
{
	unsigned long position = 0, mode, partition = 0, rotation = 0, selection = 0;
	unsigned long subsets, channel, endpoint, texel;
	unsigned long endpoints[6][4];
	unsigned long subset_of[16];
	unsigned long indices[16], secondary_indices[16];

	for (mode = 0; mode < 8 && !(block[0] & (1 << mode)); mode++)
		;
	if (mode == 8)
	{
		for (texel = 0; texel < 16; texel++)
			texels[texel] = 0;
		return;
	}
	position = mode + 1;
	subsets = bc7_modes[mode].subsets;
	partition = bc7_bits(block, &position, bc7_modes[mode].partition_bits);
	rotation = bc7_bits(block, &position, bc7_modes[mode].rotation_bits);
	selection = bc7_bits(block, &position, bc7_modes[mode].selection_bits);
	/* (the endpoints' red, then green, blue and alpha) */
	for (channel = 0; channel < 4; channel++)
	{
		unsigned long bits = channel < 3 ? bc7_modes[mode].color_bits : bc7_modes[mode].alpha_bits;

		for (endpoint = 0; endpoint < subsets * 2; endpoint++)
			endpoints[endpoint][channel] = bits ? bc7_bits(block, &position, bits) : 255;
	}
	/* (each endpoint's p-bit, or each subset's shared one, below its
	channels' bits; then each channel made 8 bits) */
	for (endpoint = 0; endpoint < subsets * 2; endpoint++)
	{
		unsigned long pbit = 0;
		BOOL has_pbit = bc7_modes[mode].endpoint_pbits || bc7_modes[mode].shared_pbits;

		if (bc7_modes[mode].endpoint_pbits)
			pbit = bc7_bits(block, &position, 1);
		else if (bc7_modes[mode].shared_pbits && !(endpoint & 1))
			pbit = bc7_bits(block, &position, 1);
		else if (bc7_modes[mode].shared_pbits)
			pbit = (block[(position - 1) >> 3] >> ((position - 1) & 7)) & 1;
		for (channel = 0; channel < 4; channel++)
		{
			unsigned long bits = channel < 3 ? bc7_modes[mode].color_bits : bc7_modes[mode].alpha_bits;
			unsigned long value = endpoints[endpoint][channel];

			if (!bits)
				continue;
			if (has_pbit)
			{
				value = (value << 1) | pbit;
				bits++;
			}
			value <<= 8 - bits;
			endpoints[endpoint][channel] = value | (value >> bits);
		}
	}
	for (texel = 0; texel < 16; texel++)
	{
		if (subsets == 2)
			subset_of[texel] = (bc7_partitions2[partition] >> texel) & 1;
		else if (subsets == 3)
			subset_of[texel] = (bc7_partitions3[partition] >> (texel * 2)) & 3;
		else
			subset_of[texel] = 0;
	}
	/* (each subset's anchor texel's index a bit short, its top bit 0) */
	for (texel = 0; texel < 16; texel++)
	{
		BOOL anchor = texel == 0 ||
			(subsets == 2 && texel == bc7_anchors2[partition]) ||
			(subsets == 3 && (texel == bc7_anchors3[0][partition] || texel == bc7_anchors3[1][partition]));

		indices[texel] = bc7_bits(block, &position, bc7_modes[mode].index_bits - (anchor ? 1 : 0));
	}
	for (texel = 0; texel < 16; texel++)
	{
		secondary_indices[texel] = bc7_modes[mode].secondary_index_bits ?
			bc7_bits(block, &position, bc7_modes[mode].secondary_index_bits - (texel == 0 ? 1 : 0)) : 0;
	}
	for (texel = 0; texel < 16; texel++)
	{
		unsigned long *e0 = endpoints[subset_of[texel] * 2], *e1 = endpoints[subset_of[texel] * 2 + 1];
		unsigned long color_index = indices[texel], color_bits = bc7_modes[mode].index_bits;
		unsigned long alpha_index = indices[texel], alpha_bits = bc7_modes[mode].index_bits;
		unsigned long value[4], swap;

		if (bc7_modes[mode].secondary_index_bits)
		{
			if (selection)
			{
				color_index = secondary_indices[texel];
				color_bits = bc7_modes[mode].secondary_index_bits;
			}
			else
			{
				alpha_index = secondary_indices[texel];
				alpha_bits = bc7_modes[mode].secondary_index_bits;
			}
		}
		for (channel = 0; channel < 3; channel++)
			value[channel] = bc7_interpolate(e0[channel], e1[channel], color_index, color_bits);
		value[3] = bc7_modes[mode].alpha_bits ? bc7_interpolate(e0[3], e1[3], alpha_index, alpha_bits) : 255;
		/* (a rotation's channel swapped with alpha) */
		if (rotation)
		{
			swap = value[3];
			value[3] = value[rotation - 1];
			value[rotation - 1] = swap;
		}
		texels[texel] = argb(value[3], value[0], value[1], value[2]);
	}
}

static void bc7_decode_level(const unsigned char *source, unsigned long width, unsigned long height,
	unsigned long depth, unsigned long *destination)
{
	unsigned long blocks_x = (width + 3) / 4, blocks_y = (height + 3) / 4;
	unsigned long z, bx, by, x, y;

	for (z = 0; z < depth; z++)
	{
		for (by = 0; by < blocks_y; by++)
		{
			for (bx = 0; bx < blocks_x; bx++)
			{
				unsigned long texels[16];

				bc7_decode_block(source + ((z * blocks_y + by) * blocks_x + bx) * 16, texels);
				for (y = 0; y < 4; y++)
				{
					for (x = 0; x < 4; x++)
					{
						unsigned long px = bx * 4 + x, py = by * 4 + y;

						if (px < width && py < height)
							destination[(z * height + py) * width + px] = texels[y * 4 + x];
					}
				}
			}
		}
	}
}

#ifdef HALO_GLES
/* ---------- DXT decoding, for ES drivers without S3TC (Mali) */

static unsigned long color565(unsigned long value)
{
	return argb(255, expand5(value >> 11), expand6((value >> 5) & 0x3f), expand5(value & 0x1f));
}

static unsigned long mix(unsigned long a, unsigned long b, unsigned long weight_a, unsigned long weight_b,
	unsigned long divisor)
{
	unsigned long result = 0;
	int shift;

	for (shift = 0; shift < 24; shift += 8)
	{
		unsigned long channel = (((a >> shift) & 0xff) * weight_a + ((b >> shift) & 0xff) * weight_b) / divisor;

		result |= channel << shift;
	}
	return result | 0xff000000UL;
}

/* one 4x4 block's colors; dxt1 selects the punch-through alpha mode */
static void dxt_color_block(const unsigned char *block, BOOL dxt1, unsigned long colors[16])
{
	unsigned long c0 = block[0] | (block[1] << 8);
	unsigned long c1 = block[2] | (block[3] << 8);
	unsigned long palette[4];
	unsigned long bits = block[4] | (block[5] << 8) | ((unsigned long)block[6] << 16) | ((unsigned long)block[7] << 24);
	int index;

	palette[0] = color565(c0);
	palette[1] = color565(c1);
	if (c0 > c1 || !dxt1)
	{
		palette[2] = mix(palette[0], palette[1], 2, 1, 3);
		palette[3] = mix(palette[0], palette[1], 1, 2, 3);
	}
	else
	{
		palette[2] = mix(palette[0], palette[1], 1, 1, 2);
		palette[3] = 0;
	}
	for (index = 0; index < 16; index++)
		colors[index] = palette[(bits >> (index * 2)) & 3];
}

static void dxt_decode_level(unsigned char kind, const unsigned char *source, unsigned long width, unsigned long height,
	unsigned long depth, unsigned long *destination)
{
	unsigned long blocks_x = (width + 3) / 4, blocks_y = (height + 3) / 4;
	unsigned long block_bytes = kind == _texel_dxt1 ? 8 : 16;
	unsigned long z, bx, by, x, y;

	for (z = 0; z < depth; z++)
	{
		for (by = 0; by < blocks_y; by++)
		{
			for (bx = 0; bx < blocks_x; bx++)
			{
				const unsigned char *block = source + ((z * blocks_y + by) * blocks_x + bx) * block_bytes;
				unsigned long colors[16];
				unsigned long alpha[16];
				int index;

				if (kind == _texel_dxt1)
				{
					dxt_color_block(block, TRUE, colors);
					for (index = 0; index < 16; index++)
						alpha[index] = colors[index] >> 24;
				}
				else
				{
					dxt_color_block(block + 8, FALSE, colors);
					if (kind == _texel_dxt3)
					{
						for (index = 0; index < 16; index++)
							alpha[index] = expand4((block[index / 2] >> ((index & 1) * 4)) & 0xf);
					}
					else
					{
						unsigned long a0 = block[0], a1 = block[1], values[8];
						unsigned long long bits = 0;
						int bit;

						for (bit = 0; bit < 6; bit++)
							bits |= (unsigned long long)block[2 + bit] << (bit * 8);
						values[0] = a0;
						values[1] = a1;
						if (a0 > a1)
						{
							for (index = 2; index < 8; index++)
								values[index] = ((8 - index) * a0 + (index - 1) * a1) / 7;
						}
						else
						{
							for (index = 2; index < 6; index++)
								values[index] = ((6 - index) * a0 + (index - 1) * a1) / 5;
							values[6] = 0;
							values[7] = 255;
						}
						for (index = 0; index < 16; index++)
							alpha[index] = values[(bits >> (index * 3)) & 7];
					}
				}
				for (y = 0; y < 4; y++)
				{
					for (x = 0; x < 4; x++)
					{
						unsigned long px = bx * 4 + x, py = by * 4 + y;

						if (px < width && py < height)
						{
							destination[(z * height + py) * width + px] =
								(colors[y * 4 + x] & 0x00ffffffUL) | (alpha[y * 4 + x] << 24);
						}
					}
				}
			}
		}
	}
}

#ifdef HALO_ANDROID
/* ---------- DXT1 as ASTC 4x4, for ES drivers with ASTC and no S3TC (display.dxt1_astc): dxt1_astc.h, which
Android's Vulkan renderer shares */

#define GL_COMPRESSED_RGBA_ASTC_4x4_KHR 0x93b0

#include "dxt1_astc.h"
#endif
#endif

static GLenum compressed_format(unsigned char kind)
{
	switch (kind)
	{
	case _texel_dxt1: return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
	case _texel_dxt3: return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
	default: return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
	}
}

/* ---------- upload */

/* debug.texture_dump_directory writes level 0 of every upload as a TGA, read back from GL */
static void texture_dump(GLenum target, const struct xgpu_texture_description *description, GLenum format)
{
#ifdef HALO_GLES
	/* ES cannot read textures back */
	(void)target;
	(void)description;
	(void)format;
}
#else
	static unsigned long dump_index = 0;
	const char *directory = *config_string("debug.texture_dump_directory") ?
		config_string("debug.texture_dump_directory") : NULL;
	unsigned long width = description->width, height = description->height;
	unsigned char header[18];
	unsigned char *pixels;
	char path[512];
	FILE *file;

	if (!directory || target != GL_TEXTURE_2D)
		return;
	pixels = malloc(width * height * 4);
	if (!pixels)
		return;
	glGetTexImage(GL_TEXTURE_2D, 0, format, GL_UNSIGNED_BYTE, pixels);
	snprintf(path, sizeof(path), "%s/tex%05lu_fmt%02x_%lux%lu.tga", directory, dump_index++,
		(unsigned)description->format, width, height);
	file = fopen(path, "wb");
	if (file)
	{
		memset(header, 0, sizeof(header));
		header[2] = 2;
		header[12] = (unsigned char)width; header[13] = (unsigned char)(width >> 8);
		header[14] = (unsigned char)height; header[15] = (unsigned char)(height >> 8);
		header[16] = 32; header[17] = 0x28;
		fwrite(header, 1, sizeof(header), file);
		fwrite(pixels, 4, width * height, file);
		fclose(file);
	}
	free(pixels);
}
#endif

/* ---------- Custom Edition channel orders

Halo PC keeps what some textures hold in other channels than the game reads
it from (enum custom_edition_channel_order): a model shader's multipurpose
masks, and a HUD meter's shape and fill order. The Custom Edition map
loading says which texels hold which order as they arrive
(port/linux/game/custom_edition_bitmaps.c), and textures made of them are
sampled with each channel taken from where Halo PC keeps it, which leaves
them as compressed as they were. Addresses stay listed until other texels
arrive there, which the loading also says, or the map goes; the game and the
renderer share a thread. */

/* for each order, the channel (red, green, blue, alpha) of the texels each
channel is sampled from */
static const unsigned char custom_edition_channel_sources[NUMBER_OF_CUSTOM_EDITION_CHANNEL_ORDERS][4] =
{
	{ 0, 1, 2, 3 },
	/* specular, self-illumination, color change and the auxiliary mask */
	{ 2, 1, 3, 0 },
	/* the fill order in color, the shape in alpha */
	{ 3, 3, 3, 0 },
	/* Explicit Xbox-order HUD artwork must not be converted per draw. */
	{ 0, 1, 2, 3 },
};

struct custom_edition_texels
{
	unsigned long address;
	unsigned char channel_order;
	int normalized;
};

static struct custom_edition_texels *custom_edition_texels;
static unsigned long custom_edition_texel_count;
static unsigned long custom_edition_texel_capacity;

static int custom_edition_hud_meter_active;

/* changes whenever looking a texture header up again might give something
other than it gave: a texture dropped, a frame begun, a replacement (high-res
text, menu art, a HUD placeholder, an MCC texture, a render target) or a
texel order registered, the meter's channels turned on or off. Until it
does, and while no watched page is written, a lookup that gave the
texture's own pixels (xgpu_texture_description.direct) gives them again. */
static unsigned long texture_lookup_serial = 1;

void xgpu_texture_lookups_changed(void)
{
	texture_lookup_serial++;
}

unsigned long xgpu_texture_lookup_serial(void)
{
	return texture_lookup_serial;
}

void halo_custom_edition_hud_meter(int active)
{
	if (custom_edition_hud_meter_active != active)
		texture_lookup_serial++;
	custom_edition_hud_meter_active = active;
}

/* the order of the texels at address */
static unsigned char custom_edition_texels_order(unsigned long address)
{
	unsigned long index;

	for (index = 0; index < custom_edition_texel_count; index++)
	{
		if (custom_edition_texels[index].address == address)
			return custom_edition_texels[index].channel_order;
	}
	return _custom_edition_channels_xbox;
}

void halo_custom_edition_texels_register(const void *texels, unsigned char channel_order, int normalized)
{
	unsigned long address = (unsigned long)xbox_address(texels); /* AE hook: the Xbox address the cache keeps (64-bit builds) */
	unsigned long index;

	texture_lookup_serial++;
	if (channel_order >= NUMBER_OF_CUSTOM_EDITION_CHANNEL_ORDERS)
		channel_order = _custom_edition_channels_xbox;
	for (index = 0; index < custom_edition_texel_count && custom_edition_texels[index].address != address; index++)
	{
	}
	if (index < custom_edition_texel_count)
	{
		if (channel_order == _custom_edition_channels_xbox && !normalized)
			custom_edition_texels[index] = custom_edition_texels[--custom_edition_texel_count];
		else
		{
			custom_edition_texels[index].channel_order = channel_order;
			custom_edition_texels[index].normalized = normalized;
		}
	}
	else if (channel_order != _custom_edition_channels_xbox || normalized)
	{
		if (custom_edition_texel_count == custom_edition_texel_capacity)
		{
			unsigned long capacity = custom_edition_texel_capacity ? custom_edition_texel_capacity * 2 : 64;
			struct custom_edition_texels *grown = realloc(custom_edition_texels, capacity * sizeof(*grown));

			if (!grown)
			{
				platform_log("no memory to list the texels at %08lx: they are sampled in Halo PC's channel order",
					address);
				return;
			}
			custom_edition_texels = grown;
			custom_edition_texel_capacity = capacity;
		}
		custom_edition_texels[custom_edition_texel_count].address = address;
		custom_edition_texels[custom_edition_texel_count].channel_order = channel_order;
		custom_edition_texels[custom_edition_texel_count].normalized = normalized;
		custom_edition_texel_count++;
	}
}

/* Existing callers register only channel order; replacing an address also
clears the CE coordinate convention previously associated with its pixels. */
void halo_custom_edition_texels_channels(const void *texels, unsigned char channel_order)
{
	halo_custom_edition_texels_register(texels, channel_order, FALSE);
}

static int custom_edition_texels_normalized(unsigned long address)
{
	unsigned long index;

	for (index = 0; index < custom_edition_texel_count; index++)
	{
		if (custom_edition_texels[index].address == address)
			return custom_edition_texels[index].normalized;
	}
	return FALSE;
}

void halo_custom_edition_texels_forget(void)
{
	texture_lookup_serial++;
	custom_edition_hud_meter_active = 0;
	free(custom_edition_texels);
	custom_edition_texels = NULL;
	custom_edition_texel_count = 0;
	custom_edition_texel_capacity = 0;
}


#ifndef HALO_GLES
/* The shadow caster discards alpha <= 127/255. Linear filtering at level
   zero cannot go below the smallest texel. Include the padding in partial
   DXT blocks so that the test can only err on the side of sampling. */
static BOOL base_level_opaque(unsigned char kind, const unsigned char *source,
	const unsigned long *converted, unsigned long width, unsigned long height)
{
	unsigned long i, count;
	if (converted)
	{
		count = width * height;
		/* (all four alpha values pass exactly when they share the high bit) */
		for (i = 0; i < (count & ~3UL); i += 4)
			if (!(converted[i] & converted[i + 1] & converted[i + 2] & converted[i + 3] & 0x80000000UL))
				return FALSE;
		for (; i < count; i++)
			if ((converted[i] >> 24) <= 127) return FALSE;
		return count != 0;
	}
	count = ((width + 3) / 4) * ((height + 3) / 4);
	for (i = 0; i < count; i++)
	{
		unsigned int j;
		if (kind == _texel_dxt1)
		{
			unsigned int c0 = source[0] | (source[1] << 8);
			unsigned int c1 = source[2] | (source[3] << 8);
			if (c0 <= c1)
				for (j = 4; j < 8; j++)
					if (source[j] & (source[j] >> 1) & 0x55) return FALSE;
			source += 8;
		}
		else if (kind == _texel_dxt3)
		{
			for (j = 0; j < 8; j++)
				if ((source[j] & 0x88) != 0x88) return FALSE;
			source += 16;
		}
		else if (kind == _texel_dxt5)
		{
			/* Both endpoints must pass to accept all interpolants. In
			   six-alpha mode indices 6 and 7 are fixed at zero and one. */
			unsigned int solid = (source[0] > 127) | ((source[1] > 127) << 1);
			if (solid == 3) solid |= source[0] > source[1] ? 0xfc : 0x3c;
			if (source[0] <= source[1]) solid |= 0x80;
			for (j = 2; j < 8; j += 3)
			{
				unsigned int k, bits = source[j] | (source[j+1] << 8) | (source[j+2] << 16);
				for (k = 0; k < 8; k++, bits >>= 3)
					if (!(solid & (1u << (bits & 7)))) return FALSE;
			}
			source += 16;
		}
		else return FALSE;
	}
	return count != 0;
}

/* Preserve the source's eight alpha bits and the ordinary caster sampler.
   Reuse the base level decoder, then pack alpha into its own buffer in place. */
GLuint xgpu_upload_shadow_mask(struct xgpu_texture_description const *description,
	void const *pixels, unsigned long bytes)
{
	unsigned long width = description->width, height = description->height;
	unsigned long i, count = width * height;
	unsigned long *converted;
	unsigned char *alpha;
	GLuint mask = 0;
	if (!pixels || description->format != D3DFMT_A8R8G8B8 || description->linear ||
		description->depth != 1 || description->cube_map || !width || !height ||
		width > 8192 || height > 8192 || (width & (width - 1)) || (height & (height - 1)) ||
		count > 4 * 1024 * 1024 || count > bytes / 4) return 0;
	converted = malloc(count * sizeof(*converted));
	if (!converted) return 0;
	if (decode_level(description, 0, pixels, NULL, converted))
	{
		alpha = (unsigned char *)converted;
		for (i = 0; i < count; i++) alpha[i] = (unsigned char)(converted[i] >> 24);
		glGenTextures(1, &mask);
		if (mask)
		{
			glBindTexture(GL_TEXTURE_2D, mask);
			xgpu_gl_state_invalidate();
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_A, GL_RED);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, alpha);
			if (glGetError() != GL_NO_ERROR)
			{
				glDeleteTextures(1, &mask);
				mask = 0;
			}
		}
	}
	free(converted);
	return mask;
}

#endif

static void upload(GLuint texture, GLenum target, struct xgpu_texture_description *description,
	const unsigned char *base, const D3DCOLOR *palette, unsigned char channel_order)
{
	struct format_information information = format_information(description->format);
	unsigned long face_count = description->cube_map ? 6 : 1;
	unsigned long face_size = xgpu_texture_face_size(description);
	unsigned long largest = description->width * description->height * description->depth;
	BOOL decode_compressed = FALSE;
#ifndef HALO_GLES
	BOOL base_opaque = FALSE;
#endif
	unsigned long *converted;
	unsigned char *astc = NULL;
	unsigned long face, level;

#ifdef HALO_GLES
	decode_compressed = description->compressed && !xgpu_capabilities.s3tc;
#endif
	if (information.kind == _texel_bc7)
		decode_compressed = TRUE;
#ifdef HALO_ANDROID
	/* (DXT1 as ASTC 4x4, its bits moved instead of decoded: dxt1_astc_block) */
	if (decode_compressed && information.kind == _texel_dxt1 && target != GL_TEXTURE_3D &&
		xgpu_capabilities.astc && config_boolean("display.dxt1_astc"))
	{
		astc = malloc(((description->width + 3) / 4) * ((description->height + 3) / 4) * 16);
		if (!astc)
		{
			platform_log("textures: no memory to convert a %lux%lux%lu texture; it is not drawn",
				description->width, description->height, description->depth);
			return;
		}
		decode_compressed = FALSE;
	}
#endif
#ifdef HALO_WEB
	/* WebGL's S3TC takes 2D textures whose sides are multiples of 4; and a
	texture whose channels are where Halo PC keeps them is decoded, to put
	them in order (WebGL 2 has no texture swizzle) */
	decode_compressed |= description->compressed &&
		(target == GL_TEXTURE_3D || (description->width & 3) || (description->height & 3) ||
			channel_order != _custom_edition_channels_xbox);
#endif
	converted = description->compressed && !decode_compressed ? NULL : malloc(largest * sizeof(unsigned long));
	if (!converted && !(description->compressed && !decode_compressed))
	{
		platform_log("textures: no memory to convert a %lux%lux%lu texture; it is not drawn",
			description->width, description->height, description->depth);
		return;
	}
	glBindTexture(target, texture);
	xgpu_gl_state_invalidate();
	/* the channel of the texels each channel is sampled from, set on every
	upload: a texture object can be reused for other texels (WebGL 2 has no
	texture swizzle: the converted texels' channels are put in order before
	they are uploaded instead, below; there it is only mods' textures, as
	Custom Edition maps do not run there) */
#ifndef HALO_WEB
	{
		GLint channels[4] = { GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA };

#ifdef HALO_GLES
		/* converted texels are BGRA in memory (32-bit ARGB words); ES takes
		RGBA */
		if (converted)
		{
			channels[0] = GL_BLUE;
			channels[2] = GL_RED;
		}
#endif
		/* a Halo PC HUD meter: its fill order (alpha) sampled as the color,
		its shape (the color) as alpha, as the Xbox's meter shader reads
		them (D3DCOMMON_PORT_PC_METER) */
		if (description->pc_meter)
		{
			GLint red = channels[0];

			channels[0] = channels[1] = channels[2] = channels[3];
			channels[3] = red;
		}
		/* a Halo PC multipurpose map: specular (blue), self-illumination
		(green), color change (alpha) and the auxiliary mask (red) sampled
		where the Xbox's model shaders read them, red, green, blue and alpha
		(D3DCOMMON_PORT_PC_MULTIPURPOSE) */
		else if (description->pc_multipurpose)
		{
			GLint red = channels[0];

			channels[0] = channels[2];
			channels[2] = channels[3];
			channels[3] = red;
		}
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, channels[0]);
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, channels[1]);
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, channels[2]);
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, channels[3]);
	}
#endif
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, (GLint)description->levels - 1);
	for (face = 0; face < face_count; face++)
	{
		GLenum image_target = description->cube_map ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + face : target;

		for (level = 0; level < description->levels; level++)
		{
			const unsigned char *source = base + face * face_size + xgpu_texture_level_offset(description, level);
			GLsizei width = (GLsizei)level_dimension(description->width, level);
			GLsizei height = (GLsizei)level_dimension(description->height, level);
			GLsizei depth = (GLsizei)level_dimension(description->depth, level);

			/* (Halo PC's cube map: its levels one after another, each the six
			faces', the second and third swapped) */
			if (description->pc_layout && description->cube_map)
				source = base + xgpu_texture_level_offset(description, level) * 6 +
					(face == 1 ? 2 : face == 2 ? 1 : face) * level_bytes(description, level);

			if (astc)
			{
#ifdef HALO_ANDROID
				dxt1_astc_level(source, (unsigned long)width, (unsigned long)height, astc);
				glCompressedTexImage2D(image_target, (GLint)level, GL_COMPRESSED_RGBA_ASTC_4x4_KHR, width, height, 0,
					(GLsizei)(((width + 3) / 4) * ((height + 3) / 4) * 16), astc);
#endif
			}
			else if (description->compressed && !decode_compressed)
			{
				if (target == GL_TEXTURE_3D)
					glCompressedTexImage3D(image_target, (GLint)level, compressed_format(information.kind), width, height, depth, 0,
						(GLsizei)level_bytes(description, level), source);
				else
					glCompressedTexImage2D(image_target, (GLint)level, compressed_format(information.kind), width, height, 0,
						(GLsizei)level_bytes(description, level), source);
			}
			else
			{
				if (information.kind == _texel_bc7)
					bc7_decode_level(source, (unsigned long)width, (unsigned long)height, (unsigned long)depth,
						converted);
				else
#ifdef HALO_GLES
				if (decode_compressed)
					dxt_decode_level(information.kind, source, (unsigned long)width, (unsigned long)height,
						(unsigned long)depth, converted);
				else
#endif
				if (!decode_level(description, level, source, palette, converted))
				{
					platform_log("textures: no memory to convert a %lux%lux%lu texture; it is not drawn",
						description->width, description->height, description->depth);
					free(converted);
					return;
				}
#ifdef HALO_WEB
				{
					/* BGRA (32-bit ARGB words) to the RGBA WebGL takes, each
					channel from where the texels keep it */
					unsigned long texel, count = (unsigned long)width * (unsigned long)height * (unsigned long)depth;

					for (texel = 0; texel < count; texel++)
					{
						unsigned long value = converted[texel];

						if (channel_order == _custom_edition_channels_xbox)
						{
							converted[texel] = (value & 0xff00ff00UL) | ((value >> 16) & 0xffUL) | ((value & 0xffUL) << 16);
						}
						else
						{
							/* (red, green, blue and alpha, as stored) */
							unsigned long stored[4];
							unsigned long channel;

							stored[0] = (value >> 16) & 0xffUL;
							stored[1] = (value >> 8) & 0xffUL;
							stored[2] = value & 0xffUL;
							stored[3] = (value >> 24) & 0xffUL;
							converted[texel] = 0;
							for (channel = 0; channel < 4; channel++)
								converted[texel] |= stored[custom_edition_channel_sources[channel_order][channel]] << (8 * channel);
						}
					}
				}
#endif
#ifdef HALO_BIG_ENDIAN
				/* (each texel is a host word, 0xAARRGGBB: GL_BGRA's bytes are a
				little-endian word's) */
				{
					unsigned long texel, texels = (unsigned long)width * (unsigned long)height *
						(unsigned long)(target == GL_TEXTURE_3D ? depth : 1);

					for (texel = 0; texel < texels; texel++)
						converted[texel] = __builtin_bswap32(converted[texel]);
				}
#endif
				if (target == GL_TEXTURE_3D)
					glTexImage3D(image_target, (GLint)level, GL_RGBA8, width, height, depth, 0, GL_BGRA, GL_UNSIGNED_BYTE, converted);
				else
					glTexImage2D(image_target, (GLint)level, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, converted);
			}
#ifndef HALO_GLES
			if (level == 0 && target == GL_TEXTURE_2D && modern_shadows_enabled() && custom_edition_channel_sources[channel_order][3] == 3 && information.kind != _texel_p8)
				base_opaque = base_level_opaque(information.kind, source, converted, width, height);
#endif
		}
	}
	free(converted);
	free(astc);
#ifndef HALO_GLES
	if (base_opaque)
	{
		GLenum error = glGetError();
		if (error == GL_NO_ERROR) description->base_opaque = TRUE;
		else platform_log("textures: opacity unknown after GL error %lx", (unsigned long)error);
	}
#endif
	texture_dump(target, description, GL_BGRA);
}

#ifndef HALO_GLES
/* The renderer uploads many textures in the same frame. GL has consumed
the client pixels when it returns, so the next upload can reuse their pages. */
static unsigned long *mcc_decode_buffer;
static unsigned long mcc_decode_capacity;

void xgpu_mcc_decode_dispose(void)
{
	if (!mcc_decode_buffer) return;
	free(mcc_decode_buffer);
	mcc_decode_buffer = NULL;
	mcc_decode_capacity = 0;
}
#endif

static unsigned long *mcc_decode_pixels(unsigned long count, unsigned long **temporary)
{
#ifndef HALO_GLES
	/* (free before growing in the 32-bit address space, and keep at
	most one 2048-square level until the next frame) */
	if (count > mcc_decode_capacity) xgpu_mcc_decode_dispose();
	if (count <= 2048UL * 2048)
	{
		if (!mcc_decode_buffer)
		{
			mcc_decode_buffer = malloc(count * sizeof(unsigned long));
			if (mcc_decode_buffer) mcc_decode_capacity = count;
		}
		return mcc_decode_buffer;
	}
#endif
	*temporary = malloc(count * sizeof(unsigned long));
	return *temporary;
}

/* MCC bounded immutable upload. The original guest-memory uploader above
 * remains unchanged; native format decoding is shared, ownership is separate. */
BOOL xgpu_mcc_texture_upload(GLuint texture, GLenum target, struct xgpu_texture_description *description,
	void const *pixels, unsigned long bytes, const D3DCOLOR *palette)
{
	const unsigned char *base = pixels;
	struct format_information information = format_information(description->format);
	unsigned long face_count = description->cube_map ? 6 : 1;
	unsigned long face_size = xgpu_texture_face_size(description);
	unsigned long largest = description->width * description->height * description->depth;
	BOOL decode_compressed = FALSE;
	GLenum pixel_format = GL_BGRA;
#ifndef HALO_GLES
	BOOL base_opaque = FALSE;
	BOOL storage = FALSE;
#endif
	unsigned long *converted, *temporary = NULL;
	unsigned long face, level;
	GLenum gl_error;
	GLint maximum;
	description->base_opaque = FALSE;
	/* MCC effects can use a 15360-pixel strip. Keep the legacy texture cache's
	 * size policy unchanged; this entry point owns only checked MCC pixels. */
	if (!base || !description->width || !description->height || !description->depth ||
		description->width > 16384 || description->height > 16384 || description->depth > 512 ||
		(description->depth > 1 && (description->width > 512 || description->height > 512)) ||
		!description->levels || description->levels > 14 || !face_size || face_size > bytes / face_count ||
		information.kind == _texel_unknown) goto failed;
	glGetIntegerv(target == GL_TEXTURE_CUBE_MAP ? GL_MAX_CUBE_MAP_TEXTURE_SIZE :
		target == GL_TEXTURE_3D ? GL_MAX_3D_TEXTURE_SIZE : GL_MAX_TEXTURE_SIZE, &maximum);
	if (maximum <= 0 || description->width > (unsigned long)maximum ||
		description->height > (unsigned long)maximum || description->depth > (unsigned long)maximum) {
		platform_log("mcc textures: %lux%lux%lu exceeds this GPU's %d-texel limit",
			description->width,description->height,description->depth,maximum);
		goto failed;
	}
	/* Account for this upload's errors independently of earlier rendering. */
	gl_error = glGetError();
	if (gl_error != GL_NO_ERROR)
		platform_log("mcc textures: prior GL error %lx", (unsigned long)gl_error);

#ifdef HALO_GLES
	decode_compressed = description->compressed && !xgpu_capabilities.s3tc;
#endif
#ifdef HALO_WEB
	/* WebGL S3TC accepts only 2D faces with block-aligned dimensions.
	 * Decode other MCC shapes before uploading them as ordinary RGBA. */
	decode_compressed |= description->compressed &&
		(target == GL_TEXTURE_3D || (description->width & 3) || (description->height & 3));
#endif
	converted = description->compressed && !decode_compressed ? NULL : mcc_decode_pixels(largest, &temporary);
	if (!converted && !(description->compressed && !decode_compressed))
	{
		platform_log("mcc textures: no memory to convert a %lux%lux%lu texture; it is not drawn",
			description->width, description->height, description->depth);
		goto failed;
	}
	glBindTexture(target, texture);
	xgpu_gl_state_invalidate();
	/* The bridge owns a fresh texture for this whole mip chain. Allocate it
	   once so the driver needn't redefine storage as each level arrives. */
#ifndef HALO_GLES
	if (glTexStorage2D && target == GL_TEXTURE_2D && !description->compressed && /* AE hook: none on macOS's OpenGL 4.1 */
		description->levels <= 1 + floor_log2(description->width > description->height ?
			description->width : description->height))
	{
		glTexStorage2D(target, description->levels, GL_RGBA8, description->width, description->height);
		storage = TRUE;
		pixel_format = GL_RGBA;
	}
#endif
	/* WebGL has no texture swizzle; converted channels are ordered below. */
#ifndef HALO_WEB
	{
		GLint channels[4] = { GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA };

#ifdef HALO_GLES
		/* converted texels are BGRA in memory (32-bit ARGB words); ES takes
		RGBA */
		if (converted)
#else
		/* Store BGRA bytes unchanged. Swap red and blue when sampling
		   instead of asking the driver to convert the entire image. */
		if (storage)
#endif
		{
			channels[0] = GL_BLUE;
			channels[2] = GL_RED;
		}

		glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, channels[0]);
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, channels[1]);
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, channels[2]);
		glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, channels[3]);
	}
#endif
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, (GLint)description->levels - 1);
	for (face = 0; face < face_count; face++)
	{
		GLenum image_target = description->cube_map ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + face : target;

		for (level = 0; level < description->levels; level++)
		{
			const unsigned char *source = base + face * face_size + xgpu_texture_level_offset(description, level);
			GLsizei width = (GLsizei)level_dimension(description->width, level);
			GLsizei height = (GLsizei)level_dimension(description->height, level);
			GLsizei depth = (GLsizei)level_dimension(description->depth, level);

			if (description->compressed && !decode_compressed)
			{
				if (target == GL_TEXTURE_3D)
					glCompressedTexImage3D(image_target, (GLint)level, compressed_format(information.kind), width, height, depth, 0,
						(GLsizei)level_bytes(description, level), source);
				else
					glCompressedTexImage2D(image_target, (GLint)level, compressed_format(information.kind), width, height, 0,
						(GLsizei)level_bytes(description, level), source);
			}
			else
			{
#ifdef HALO_GLES
				if (decode_compressed)
					dxt_decode_level(information.kind, source, (unsigned long)width, (unsigned long)height,
						(unsigned long)depth, converted);
				else
#endif
				if (!decode_level(description, level, source, palette, converted))
				{
					platform_log("mcc textures: no memory to convert a %lux%lux%lu texture; it is not drawn",
						description->width, description->height, description->depth);
					free(temporary);
					goto failed;
				}
#ifdef HALO_WEB
				/* Decoders produce ARGB words (BGRA bytes). Change only our
				 * upload buffer, including every mip and volume slice. */
				{
					unsigned long texel, count = (unsigned long)width * height * depth;
					for (texel = 0; texel < count; texel++)
					{
						unsigned long value = converted[texel];
						converted[texel] = (value & 0xff00ff00UL) |
							((value >> 16) & 0xffUL) | ((value & 0xffUL) << 16);
					}
				}
#endif
#ifndef HALO_GLES
				if (storage)
					glTexSubImage2D(target, (GLint)level, 0, 0, width, height, pixel_format, GL_UNSIGNED_BYTE, converted);
				else
#endif
				if (target == GL_TEXTURE_3D)
					glTexImage3D(image_target, (GLint)level, GL_RGBA8, width, height, depth, 0, GL_BGRA, GL_UNSIGNED_BYTE, converted);
				else
					glTexImage2D(image_target, (GLint)level, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, converted);
			}
#ifndef HALO_GLES
			if (level == 0 && target == GL_TEXTURE_2D && modern_shadows_enabled() && information.kind != _texel_p8)
				base_opaque = base_level_opaque(information.kind, source, converted, width, height);
#endif
		}
	}
	free(temporary);
	gl_error = glGetError();
	if (gl_error != GL_NO_ERROR) {
		platform_log("mcc textures: upload failed, GL error %lx", (unsigned long)gl_error);
		goto failed;
	}
#ifndef HALO_GLES
	description->base_opaque = base_opaque;
#endif
	texture_dump(target, description, pixel_format);
	return TRUE;
failed:
#ifndef HALO_GLES
	xgpu_mcc_decode_dispose();
#endif
	return FALSE;
}

/* ---------- MCC's textures (port/linux/src/mcc_texture_bridge.c): their GL
copies, by their registered headers, made from the registry's pixels */

#define MCC_GL_TEXTURE_BUCKETS 512

struct mcc_gl_texture
{
	struct mcc_gl_texture *next;
	const DWORD *resource;
	GLuint texture;
	D3DCOLOR palette[256];
	BOOL palette_present;
	BOOL base_opaque;
#ifndef HALO_GLES
	GLuint shadow_mask;
	BOOL mask_checked;
	unsigned long mask_bytes;
#endif
};

static struct mcc_gl_texture *mcc_gl_textures[MCC_GL_TEXTURE_BUCKETS];

#ifndef HALO_GLES
/* Only allocate a second copy for cutouts actually used by models. Limit
the extra base-level storage across all immutable textures on this map. */
static unsigned long shadow_mask_bytes;
#endif

static struct mcc_gl_texture **mcc_gl_texture_link(const DWORD *resource)
{
	struct mcc_gl_texture **link = &mcc_gl_textures[(((unsigned long)(__UINTPTR_TYPE__)resource >> 4) * 2654435761UL) %
		MCC_GL_TEXTURE_BUCKETS];

	while (*link && (*link)->resource != resource)
		link = &(*link)->next;
	return link;
}

static GLenum mcc_gl_texture_target(const struct xgpu_texture_description *description)
{
	return description->cube_map ? GL_TEXTURE_CUBE_MAP : description->depth > 1 ? GL_TEXTURE_3D : GL_TEXTURE_2D;
}

/* the copy, made (or made again for another palette) as it is drawn */
static BOOL xgpu_mcc_texture_get(const DWORD *resource, const D3DCOLOR *palette, GLuint *texture, GLenum *target,
	struct xgpu_texture_description *description)
{
	const void *pixels;
	unsigned long bytes;
	long hud_asset;
	struct mcc_gl_texture **link, *entry;

	if (!mcc_texture_bridge_source(resource, &pixels, &bytes, description, &hud_asset))
		return FALSE;
	*target = mcc_gl_texture_target(description);
	if (hud_asset >= 0 && config_boolean("display.high_res_hud"))
	{
		struct xgpu_texture_description original = *description;
		GLuint replacement = hud_hires_override_texture(hud_asset, &description->levels);

		if (replacement)
		{
			description->hires = TRUE;
			description->base_opaque = FALSE;
			*texture = replacement;
			return TRUE;
		}
		/* (allocation or upload failure keeps the original's description) */
		*description = original;
	}
	link = mcc_gl_texture_link(resource);
	entry = *link;
	if (!entry)
	{
		entry = calloc(1, sizeof(*entry));
		if (!entry)
		{
			*texture = 0;
			return TRUE;
		}
		entry->resource = resource;
		*link = entry;
	}
	if (entry->texture && description->format == 0x0b &&
		(entry->palette_present != (palette != NULL) ||
		 (palette && memcmp(entry->palette, palette, sizeof(entry->palette)))))
	{
		glDeleteTextures(1, &entry->texture);
		entry->texture = 0;
		xgpu_gl_state_invalidate();
	}
	if (!entry->texture)
	{
		GLuint created = 0;

		glGenTextures(1, &created);
		if (created && xgpu_mcc_texture_upload(created, *target, description, pixels, bytes, palette))
		{
			entry->texture = created;
			entry->palette_present = palette != NULL;
			/* (whether its base level is opaque, as the upload found) */
			entry->base_opaque = description->base_opaque;
			if (palette && description->format == 0x0b)
				memcpy(entry->palette, palette, sizeof(entry->palette));
		}
		else if (created)
		{
			glDeleteTextures(1, &created);
			xgpu_gl_state_invalidate();
		}
	}
	description->base_opaque = entry->texture && entry->base_opaque;
	*texture = entry->texture;
	return TRUE;
}

void xgpu_mcc_texture_forget(const DWORD *resource)
{
	struct mcc_gl_texture **link = mcc_gl_texture_link(resource);
	struct mcc_gl_texture *entry = *link;

	if (!entry)
		return;
	*link = entry->next;
	if (entry->texture)
	{
		glDeleteTextures(1, &entry->texture);
		xgpu_gl_state_invalidate();
	}
#ifndef HALO_GLES
	if (entry->shadow_mask)
	{
		glDeleteTextures(1, &entry->shadow_mask);
		xgpu_gl_state_invalidate();
		shadow_mask_bytes -= entry->mask_bytes;
	}
#endif
	free(entry);
}

#ifndef HALO_GLES
GLuint xgpu_mcc_shadow_mask(DWORD const *resource, GLuint texture)
{
	struct mcc_gl_texture *entry = *mcc_gl_texture_link(resource);
	struct xgpu_texture_description description;
	const void *pixels;
	unsigned long bytes;
	long hud_asset;

	if (!entry || !texture || entry->texture != texture)
		return texture;
	if (!entry->mask_checked)
	{
		entry->mask_checked = TRUE;
		if (mcc_texture_bridge_source(resource, &pixels, &bytes, &description, &hud_asset) &&
			mcc_gl_texture_target(&description) == GL_TEXTURE_2D && description.format == D3DFMT_A8R8G8B8 &&
			!description.hires && description.width * description.height <= 16 * 1024 * 1024 - shadow_mask_bytes)
		{
			entry->shadow_mask = xgpu_upload_shadow_mask(&description, pixels, bytes);
			if (entry->shadow_mask)
			{
				entry->mask_bytes = description.width * description.height;
				shadow_mask_bytes += entry->mask_bytes;
			}
		}
	}
	return entry->shadow_mask ? entry->shadow_mask : texture;
}
#endif

BOOL xgpu_mcc_texture_prepare(const DWORD *resource)
{
#ifndef HALO_GLES
	const void *pixels;
	unsigned long bytes;
	long hud_asset;
	struct xgpu_texture_description description;
	struct mcc_gl_texture **link, *entry;
	GLuint created = 0;

	if (!mcc_texture_bridge_source(resource, &pixels, &bytes, &description, &hud_asset))
		return FALSE;
	link = mcc_gl_texture_link(resource);
	if (*link && (*link)->texture)
		return FALSE;
	glGenTextures(1, &created);
	if (created && xgpu_mcc_texture_upload(created, mcc_gl_texture_target(&description), &description, pixels, bytes,
		NULL))
	{
		entry = *link;
		if (!entry && (entry = calloc(1, sizeof(*entry))) != NULL)
		{
			entry->resource = resource;
			*link = entry;
		}
		if (entry)
		{
			entry->texture = created;
			entry->palette_present = FALSE;
			return TRUE;
		}
	}
	if (created)
		glDeleteTextures(1, &created);
	xgpu_gl_state_invalidate();
#else
	(void)resource;
#endif
	return FALSE;
}

/* ---------- cache */

struct texture_entry
{
	struct texture_entry *next;
	DWORD data, format_word, size_word;
	unsigned long palette_hash;
	GLuint texture;
	GLenum target;
	struct xgpu_texture_description description;
	unsigned long address, size;
	unsigned long generation;
	unsigned long last_used_frame;
	/* the high-res HUD texture drawn in its place (hud_hires.h), or -1, as
of its settings' changes (hud_hires_settings) */
	long override;
	long pack_smooth; /* AE hook */
	unsigned long override_settings;
	GLuint hud_upscale;
	unsigned long hud_upscale_levels;
	BOOL hud_upscale_checked;
	/* the newest generation of its pages (memory_watch_generation) as of the
	memory watch serial read before it was found: the same while no watched
	page has been written since (0: never found) */
	unsigned long watched_serial, watched_generation;
#if defined(HALO_ANDROID)
	/* its menu art's texture and levels (0: none), as of menu_art_serial */
	unsigned long menu_serial;
	GLuint menu_texture;
	unsigned long menu_levels;
#endif
#if defined(HALO_ANDROID) || defined(HALO_WEB)
	/* (upstream's Custom Edition texture residency, android_ce_texture_cache.c) */
	const void *ce_resource;
#endif
};

#define TEXTURE_BUCKET_COUNT 4096
#define TEXTURE_SWEEP_SECONDS 10
#define TEXTURE_IDLE_SECONDS 30
#define TEXTURE_SWEEP_COUNT (TEXTURE_IDLE_SECONDS / TEXTURE_SWEEP_SECONDS)
#define MAXIMUM_PALETTE_VARIANTS 8

static struct texture_entry *texture_buckets[TEXTURE_BUCKET_COUNT];

/* Draws mostly bind the textures the draws before them bound. A lookup of a
texture that is not palettized is remembered with the memory watch serial it
started at: while no watched page has been written since, and no texture
has been dropped, the same lookup finds the same current texture. */
#define RECENT_TEXTURE_COUNT 512

static struct
{
	DWORD data, format_word, size_word;
	struct texture_entry *entry;
	unsigned long watch_serial;
	unsigned long drop_serial;
} recent_textures[RECENT_TEXTURE_COUNT];
static unsigned long texture_drop_serial = 1;
static unsigned long texture_frame = 0;
/* the frame of each of the last sweeps, a sweep apart, and when the next
is due */
static unsigned long texture_sweep_frames[TEXTURE_SWEEP_COUNT];
static unsigned long texture_sweep_count = 0;
static Uint64 texture_next_sweep = 0;

/* (every bit of the three mixed into the top ones: textures are aligned,
and few sizes and formats are common) */
static unsigned long bucket_index(DWORD data, DWORD format_word, DWORD size_word)
{
	unsigned long hash = (unsigned long)data * 2654435761UL ^ (unsigned long)format_word * 2246822519UL ^
		(unsigned long)size_word * 3266489917UL;

	return ((hash & 0xffffffffUL) >> 20) % TEXTURE_BUCKET_COUNT;
}

/* palettized textures are cached per palette contents: the game rewrites
palettes freely, and often cycles a texture through a few of them */
static unsigned long palette_hash(const D3DCOLOR *palette)
{
	unsigned long hash = 2166136261UL, index;

	if (!palette)
		return 0;
	for (index = 0; index < 256; index++)
		hash = (hash ^ palette[index]) * 16777619UL;
	return hash ? hash : 1;
}

/* Draws bind the same few palettes again and again. Each is remembered with
a copy of its colors: comparing them is several times faster than hashing
them again (each step of the hash waits on the one before), and finds a
palette rewritten in place as surely as hashing it does. */
#define RECENT_PALETTE_COUNT 16

static struct
{
	const D3DCOLOR *address;
	unsigned long hash;
	D3DCOLOR colors[256];
} recent_palettes[RECENT_PALETTE_COUNT];

static unsigned long palette_hash_recent(const D3DCOLOR *palette)
{
	unsigned long slot, index;
	D3DCOLOR difference = 0;

	if (!palette)
		return 0;
	/* (every bit of the address mixed into the top ones: palettes may lie a
	palette or a page apart) */
	slot = ((((uintptr_t)palette >> 6) * 2654435761UL & 0xffffffffUL) >> 24) % RECENT_PALETTE_COUNT; /* AE hook: 64-bit pointers */
	if (recent_palettes[slot].address == palette)
	{
		/* (every color compared, without stopping early: it vectorizes) */
		for (index = 0; index < 256; index++)
			difference |= recent_palettes[slot].colors[index] ^ palette[index];
		if (!difference)
			return recent_palettes[slot].hash;
	}
	memcpy(recent_palettes[slot].colors, palette, sizeof(recent_palettes[slot].colors));
	recent_palettes[slot].address = palette;
	recent_palettes[slot].hash = palette_hash(recent_palettes[slot].colors);
	return recent_palettes[slot].hash;
}

static BOOL texture_entry_pixels_valid(const struct texture_entry *entry)
{
	return platform_is_contiguous(xbox_pointer(entry->address)) && /* AE hook */
		platform_is_contiguous(xbox_pointer(entry->address + entry->size - 1)); /* AE hook */
}

/* display.high_res_hud, read again only when a setting changes: it is asked
at every bind, and config_boolean takes the settings' lock and looks the name
up among them all */
static BOOL high_res_hud(void)
{
	static unsigned long read_at = (unsigned long)-1;
	static BOOL enabled;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		enabled = config_boolean("display.high_res_hud") != 0;
	}
	return enabled;
}

/* an entry's GL texture and description: its replacement's, if it has one,
with the bitmap's own size (which its coordinates are in) */
static GLuint texture_entry_result(struct texture_entry *entry, GLenum *target,
	struct xgpu_texture_description *description)
{
	*target = entry->target;
	*description = entry->description;
	if (ae_buttons_drawn(entry->data)) /* AE hook */
		return ae_buttons_entry_texture(entry->data, description);
	/* (the high-res text's atlas, for its placeholder bitmap: text_hires.h) */
	{
		GLuint atlas = text_hires_atlas_texture(entry->data);

		if (atlas)
		{
			description->levels = 1;
			return atlas;
		}
	}
	/* (a menu's bitmap: menu_files.h) */
	{
		unsigned long levels;
		GLuint art;

#if defined(HALO_ANDROID)
		/* (looked up again only when the art registered has changed: the
		search was 1.3% of the game thread, for every texture of every draw,
		as under Vulkan: xbox_textures_vk.c) */
		if (entry->menu_serial != menu_art_serial())
		{
			entry->menu_serial = menu_art_serial();
			entry->menu_levels = 0;
			entry->menu_texture = menu_art_texture(entry->data, &entry->menu_levels);
		}
		art = entry->menu_texture;
		levels = entry->menu_levels;
#else
		art = menu_art_texture(entry->data, &levels);
#endif

		if (art)
		{
			description->levels = levels;
			description->hires = TRUE;
			return art;
		}
	}
	/* (a high-res texture drawn for some sprites, for the placeholder the
	game draws them from: hud_hires.h) */
	{
		GLuint texture = hud_hires_placeholder_texture(entry->data, &description->levels);

		if (texture)
		{
			description->hires = TRUE;
			return texture;
		}
	}
	description->hires |= entry->pack_smooth != 0; /* AE hook */
	description->hires_coverage |= entry->pack_smooth == 2; /* AE hook */
	if (entry->override >= 0)
	{
		GLuint texture = hud_hires_override_texture(entry->override, &description->levels);

		if (texture)
		{
			description->hires = TRUE;
			description->hires_coverage = hud_hires_override_coverage(entry->override);
			description->hires_point_threshold = hud_hires_override_point_threshold(entry->override);
			return texture;
		}
	}
	/* These sheets keep the map's art and coordinates. Decode through the
	 * normal format reader; the HUD module owns only the interpolation. */
	if (high_res_hud())
	{
		if (!entry->hud_upscale_checked)
		{
			long kind = hud_hires_upscale_at(entry->address, entry->description.width, entry->description.height);

			entry->hud_upscale_checked = TRUE;
			if (entry->size && !entry->description.compressed && entry->target == GL_TEXTURE_2D &&
				format_information(entry->description.format).kind != _texel_p8 &&
				entry->description.width <= 256 && entry->description.height <= 256 &&
				kind &&
				/* (AE: OpenCE's Custom Edition channel-order check left out: AE has no OpenCE CE
				loader, ChupathingyCE's loads CE maps' bitmaps in the Xbox's order; an Xbox
				address read through xbox_pointer on 64-bit) */
				platform_is_contiguous(xbox_pointer(entry->address)) &&
				platform_is_contiguous(xbox_pointer(entry->address + entry->size - 1)))
			{
				unsigned long *pixels = malloc(entry->description.width * entry->description.height * 4);

				if (pixels && decode_level(&entry->description, 0, (const unsigned char *)xbox_pointer(entry->address), NULL, pixels))
					entry->hud_upscale = hud_hires_upscale_texture((const unsigned char *)pixels,
						entry->description.width, entry->description.height, kind, &entry->hud_upscale_levels);
				free(pixels);
			}
		}
		if (entry->hud_upscale)
		{
			description->hires = TRUE;
			description->levels = entry->hud_upscale_levels;
			return entry->hud_upscale;
		}
	}
	return entry->texture;
}

/* A new texture's name. On desktop OpenGL they come 64 at a time: a
glGenTextures call each could stall Windows drivers the first time a
texture was drawn. A name holds no storage until its image is uploaded,
and the cache entry owns it once handed out. Based on work by chester
(GulchCE). */
static GLuint texture_name_new(void)
{
#if !defined(HALO_GLES) && !defined(HALO_CONSOLE_GL_LAYER) /* AE hook: HALO_GLES (the pick named HALO_GL_ES, which no build defines) */
	static GLuint names[64];
	static unsigned long name_count;

	if (!name_count)
	{
		unsigned long i;

		memset(names, 0, sizeof(names));
		glGenTextures((GLsizei)(sizeof(names) / sizeof(names[0])), names);
		for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		{
			if (names[i])
				names[name_count++] = names[i];
		}
	}
	return name_count ? names[--name_count] : 0;
#else
	GLuint texture = 0;

	glGenTextures(1, &texture);
	return texture;
#endif
}

/* texture_entry_result, saying whether it gave the texture's own pixels as
they are, which the same lookup gives again while xgpu_texture_lookup_serial
and the memory watch serial stay the same */
static GLuint texture_entry_given(struct texture_entry *entry, BOOL palettized, BOOL no_cache, GLenum *target,
	struct xgpu_texture_description *description)
{
	GLuint texture = texture_entry_result(entry, target, description);

	description->direct = texture == entry->texture && !palettized && !no_cache && !description->hires &&
		!description->ce_meter_channels;
	description->base_opaque &= description->direct;
	return texture;
}

GLuint xgpu_texture_get(const DWORD *resource, const D3DCOLOR *palette, GLenum *target,
	struct xgpu_texture_description *description)
{
	GLuint mcc_texture;
	DWORD data, format_word, size_word;
	struct texture_entry **bucket;
	struct texture_entry *entry;
	unsigned long generation;
	BOOL palettized;
	unsigned long hash;

	struct texture_entry *oldest_variant = NULL;
	unsigned long variant_count = 0;
	static int no_cache = -1;
	unsigned long recent;
	unsigned long watch_serial;

	/* Registered MCC headers bypass the native texture and memory-watch caches. */
	if (xgpu_mcc_texture_get(resource, palette, &mcc_texture, target, description))
		return mcc_texture;
	data = resource[1]; format_word = resource[3]; size_word = resource[4];
	bucket = &texture_buckets[bucket_index(data, format_word, size_word)];
	palettized = ((format_word & D3DFORMAT_FORMAT_MASK) >> D3DFORMAT_FORMAT_SHIFT) == 0x0b;
	hash = palettized ? palette_hash_recent(palette) : 0;
	recent = bucket_index(data, format_word, size_word) % RECENT_TEXTURE_COUNT;
	watch_serial = memory_watch_serial();

	/* (a texture that is not palettized has the one entry, until one is
	dropped: remembered, a page written since only means checking it) */
	entry = NULL;
	if (!palettized && recent_textures[recent].entry && recent_textures[recent].data == data &&
		recent_textures[recent].format_word == format_word && recent_textures[recent].size_word == size_word &&
		recent_textures[recent].drop_serial == texture_drop_serial)
	{
		entry = recent_textures[recent].entry;
		if (recent_textures[recent].watch_serial == watch_serial)
		{
			entry->last_used_frame = texture_frame;
			return texture_entry_given(entry, FALSE, FALSE, target, description);
		}
	}

	if (!entry)
	{
		for (entry = *bucket; entry; entry = entry->next)
		{
			if (entry->data == data && entry->format_word == format_word && entry->size_word == size_word)
			{
				if (entry->palette_hash == hash)
					break;
				variant_count++;
				if (!oldest_variant || entry->last_used_frame < oldest_variant->last_used_frame)
					oldest_variant = entry;
			}
		}
	}
	if (!entry && variant_count >= MAXIMUM_PALETTE_VARIANTS)
	{
		/* a palette that keeps changing reuses the stalest copy */
		entry = oldest_variant;
		entry->palette_hash = hash;
		entry->generation = 0;
	}
	if (!entry)
	{
		entry = calloc(1, sizeof(*entry));
		if (!entry)
		{
			xgpu_texture_describe(format_word, size_word, description);
			*target = GL_TEXTURE_2D;
			return 0;
		}
		entry->data = data;
		entry->format_word = format_word;
		entry->size_word = size_word;
		entry->palette_hash = hash;
		xgpu_texture_describe(format_word, size_word, &entry->description);
		entry->target = entry->description.cube_map ? GL_TEXTURE_CUBE_MAP :
			entry->description.depth > 1 ? GL_TEXTURE_3D : GL_TEXTURE_2D;
#ifdef HALO_64BIT
		entry->address = (unsigned int)data | PLATFORM_CONTIGUOUS_BASE; /* an Xbox address */
#else
		entry->address = (unsigned long)PLATFORM_PHYSICAL_TO_VIRTUAL(data);
#endif
		/* (a size beyond D3DDevice_GetDeviceCaps' is never uploaded: its
		byte counts would not fit in 32 bits) */
		entry->size = texture_size_supported(&entry->description) ?
			xgpu_texture_face_size(&entry->description) * (entry->description.cube_map ? 6 : 1) : 0;
		if (!entry->size)
		{
			platform_log("textures: a %lux%lux%lu texture is larger than the device takes; it is not drawn",
				entry->description.width, entry->description.height, entry->description.depth);
		}
		entry->generation = 0;
		entry->override = -1;
		entry->texture = texture_name_new();
		entry->next = *bucket;
		*bucket = entry;
	}

	if (no_cache < 0)
		no_cache = config_boolean("debug.texture_no_cache");
	/* (its pages' newest generation, found again only once a watched page
	has been written: a large texture's pages, scanned for every draw that
	bound it, were much of a frame with many objects) */
	if (entry->watched_serial && entry->watched_serial == watch_serial)
		generation = entry->watched_generation;
	else
	{
		generation = memory_watch_generation(entry->address, entry->size);
		entry->watched_serial = watch_serial;
		entry->watched_generation = generation;
	}
	if (!entry->generation || generation > entry->generation || no_cache ||
		entry->override_settings != hud_hires_settings())
	{
		/* (whose layout, as the bitmap now here is laid out) */
		entry->description.pc_layout = (resource[0] & D3DCOMMON_PORT_PC_LAYOUT) != 0;
		entry->description.pc_meter = (resource[0] & D3DCOMMON_PORT_PC_METER) != 0;
		entry->description.pc_multipurpose = (resource[0] & D3DCOMMON_PORT_PC_MULTIPURPOSE) != 0;
		/* protect first, so a write racing with the upload is noticed */
		memory_watch_protect(entry->address, entry->size);
		entry->generation = memory_watch_generation(entry->address, entry->size);
		if (!entry->generation)
			entry->generation = 1;
		/* (which bitmap is here may have changed with the pixels, and
		whether it has a stand-in with the settings) */
		if (entry->hud_upscale)
		{
			hud_hires_upscale_release(entry->hud_upscale);
			entry->hud_upscale = 0;
			xgpu_gl_state_invalidate();
		}
		entry->hud_upscale_checked = FALSE;
		entry->override = -1;
		entry->override_settings = hud_hires_settings();
		if (entry->size && !palettized && !entry->description.cube_map && entry->description.depth == 1)
		{
			unsigned long levels;

			entry->override = hud_hires_override_find(entry->address, entry->description.width,
				entry->description.height, entry->description.levels > 1 ?
				xgpu_texture_level_offset(&entry->description, 1) : xgpu_texture_face_size(&entry->description));
			if (entry->override >= 0 && !hud_hires_override_texture(entry->override, &levels))
				entry->override = -1;
		}
		ae_buttons_uploaded(entry->data, entry->address, entry->description.width, entry->description.height, entry->description.levels > 1 ? xgpu_texture_level_offset(&entry->description, 1) : xgpu_texture_face_size(&entry->description)); /* AE hook */
		entry->pack_smooth = entry->size && !palettized && !entry->description.cube_map && entry->description.depth == 1 ? ae_weapon_pack_smooth_bitmap_at(entry->address, (long)entry->description.width, (long)entry->description.height) : 0; /* AE hook */
		if (entry->description.base_opaque)
		{
			entry->description.base_opaque = FALSE;
			xgpu_texture_lookups_changed(); /* invalidate proofs on already queued draws */
		}
		if (entry->override < 0 && entry->size && texture_entry_pixels_valid(entry))
		{
			if (config_boolean("debug.texture_log"))
			{
#ifdef HALO_64BIT
				const unsigned char *bytes = xbox_pointer(entry->address);
				unsigned int index, ones = 0, zeros = 0;
#else
				const unsigned char *bytes = (const unsigned char *)entry->address;
				unsigned long index, ones = 0, zeros = 0;
#endif

				for (index = 0; index < entry->size; index++)
				{
					ones += bytes[index] == 0xff;
					zeros += bytes[index] == 0;
				}
				platform_log("texture upload %08lx fmt %02lx %lux%lu size %lu gen %lu ff %lu%% 00 %lu%%",
					(unsigned long)data, (unsigned long)entry->description.format, entry->description.width,
					entry->description.height, entry->size, entry->generation,
					ones * 100 / entry->size, zeros * 100 / entry->size);
			}
			upload(entry->texture, entry->target, &entry->description, (const unsigned char *)xbox_pointer(entry->address), palette, /* AE hook */
				custom_edition_texels_order(entry->address));
			/* A guest write during transfer makes the classification uncertain. */
			if (entry->description.base_opaque && watch_serial != memory_watch_serial())
				entry->description.base_opaque = FALSE;
			xgpu_statistics_texture_upload(entry->size);
		}
	}
	entry->last_used_frame = texture_frame;
	if (!palettized && !no_cache)
	{
		recent_textures[recent].data = data;
		recent_textures[recent].format_word = format_word;
		recent_textures[recent].size_word = size_word;
		recent_textures[recent].entry = entry;
		recent_textures[recent].watch_serial = watch_serial;
		recent_textures[recent].drop_serial = texture_drop_serial;
	}
	return texture_entry_given(entry, palettized, no_cache != 0, target, description);
}

#ifdef HALO_GL_DYNAMIC_LIGHTING
/* ---------- the dynamic lighting's fields (plasma_occlusion.c)

A field is rewritten as often as every frame, from a CPU copy of what it
holds. Through a lock it would be swizzled into the game's memory, which the
memory watch notices (every texture's recent lookup forgotten, its pages
protected again), then unswizzled again here. So its linear texels come
straight to its GL texture, and its memory is never read (as
xbox_textures_vk.c). */

static struct texture_entry *field_entry(const DWORD *resource)
{
	DWORD data = resource[1], format_word = resource[3], size_word = resource[4];
	struct texture_entry **bucket = &texture_buckets[bucket_index(data, format_word, size_word)];
	struct texture_entry *entry;

	for (entry = *bucket; entry; entry = entry->next)
	{
		if (entry->data == data && entry->format_word == format_word && entry->size_word == size_word &&
			!entry->palette_hash)
		{
			/* (a lookup before its first write made it an ordinary texture: a field from now on) */
			entry->generation = 1;
			return entry;
		}
	}
	entry = calloc(1, sizeof(*entry));
	if (!entry)
		return NULL;
	entry->data = data;
	entry->format_word = format_word;
	entry->size_word = size_word;
	xgpu_texture_describe(format_word, size_word, &entry->description);
	entry->target = GL_TEXTURE_3D;
#ifdef HALO_64BIT
	entry->address = (unsigned int)data | PLATFORM_CONTIGUOUS_BASE; /* an Xbox address */
#else
	entry->address = (unsigned long)PLATFORM_PHYSICAL_TO_VIRTUAL(data);
#endif
	entry->size = xgpu_texture_face_size(&entry->description);
	entry->generation = 1;
	entry->override = -1;
	glGenTextures(1, &entry->texture);
	entry->next = *bucket;
	*bucket = entry;
	return entry;
}

int halo_field_texture_write(const void *texture, const unsigned long *pixels, float reach)
{
	struct texture_entry *entry = field_entry((const DWORD *)texture);
	const struct xgpu_texture_description *description;

	(void)reach;
	if (!entry || !entry->texture || !pixels)
		return 0;
	description = &entry->description;
	/* (both callers' are 32-bit A8R8G8B8 volumes, of one level) */
	if (description->depth <= 1 || description->cube_map || description->compressed)
		return 0;
	glBindTexture(GL_TEXTURE_3D, entry->texture);
	xgpu_gl_state_invalidate();
	if (!entry->field)
	{
		/* (described once: its texels are only ever replaced) */
#ifndef HALO_GLES
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_R, GL_RED);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_G, GL_GREEN);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_B, GL_BLUE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_SWIZZLE_A, GL_ALPHA);
#endif
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_BASE_LEVEL, 0);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, 0);
	}
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	/* (a field's texels are grey, the one value in all four channels
	(plasma_occlusion.c, ammo_counter_falloff.c), so their order does not
	matter: RGBA, which WebGL takes, and no swizzle, which it lacks) */
	glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, (GLsizei)description->width, (GLsizei)description->height,
		(GLsizei)description->depth, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	entry->field = TRUE;
	entry->hud_upscale_checked = TRUE;
	entry->last_used_frame = texture_frame;
	xgpu_statistics_texture_upload(description->width * description->height * description->depth * 4);
	return 1;
}

/* a written field's GL texture, 0 for none: no GL call is made, so a draw's
bindings stand (plasma_occlusion_gl.c) */
GLuint xgpu_field_texture(const DWORD *resource)
{
	struct texture_entry *entry = texture_buckets[bucket_index(resource[1], resource[3], resource[4])];

	for (; entry; entry = entry->next)
	{
		if (entry->field && entry->data == resource[1] && entry->format_word == resource[3] &&
			entry->size_word == resource[4])
		{
			entry->last_used_frame = texture_frame;
			return entry->texture;
		}
	}
	return 0;
}

/* before the texture is released: its GL texture goes too, and another
texture may come to live at its address */
void halo_field_texture_forget(const void *texture)
{
	const DWORD *resource = (const DWORD *)texture;
	struct texture_entry **link = &texture_buckets[bucket_index(resource[1], resource[3], resource[4])];

	for (; *link; link = &(*link)->next)
	{
		struct texture_entry *entry = *link;

		if (entry->data == resource[1] && entry->format_word == resource[3] && entry->size_word == resource[4])
		{
			*link = entry->next;
			plasma_gl_texture_deleted(entry->texture);
			glDeleteTextures(1, &entry->texture);
			if (entry->hud_upscale)
				glDeleteTextures(1, &entry->hud_upscale);
			xgpu_gl_state_invalidate();
			texture_drop_serial++;
			free(entry);
			return;
		}
	}
}
#endif

void xgpu_texture_cache_begin_frame(void)
{
	unsigned long index, idle_since;
	unsigned long changed = hud_hires_settings_changed();
	Uint64 now;

#ifndef HALO_GLES
	xgpu_mcc_decode_dispose();
#endif
	/* (and each texture's last use is counted again: a lookup each frame) */
	texture_lookup_serial++;
	/* Refresh only map bitmaps belonging to the setting that changed. Keep
	 * decoded replacement art and world textures; rebuild native pixels on
	 * demand too, since an override may have skipped their first upload. */
	if (changed)
	{
		for (index = 0; index < TEXTURE_BUCKET_COUNT; index++)
		{
			struct texture_entry *entry;

			for (entry = texture_buckets[index]; entry; entry = entry->next)
				if (hud_hires_bitmap_affected(entry->address,
					(long)entry->description.width, (long)entry->description.height, changed))
					entry->generation = 0;
		}
		/* Recent hits bypass the generation check. Forget lookups, not textures. */
		memset(recent_textures, 0, sizeof(recent_textures));
		xgpu_gl_state_invalidate();
	}
	texture_frame++;
	now = SDL_GetTicks();
	if (now < texture_next_sweep)
		return;
	texture_next_sweep = now + TEXTURE_SWEEP_SECONDS * 1000;
	/* drop the textures not used since the sweep half a minute ago (none
	before the first sweeps, which find frame 0). The time is counted in
	seconds, not frames: 1800 frames, half a minute at 60 frames a second, is
	five seconds at 360, and a texture out of sight that long was converted
	and uploaded again when it came back into view */
	idle_since = texture_sweep_frames[texture_sweep_count % TEXTURE_SWEEP_COUNT];
	texture_sweep_frames[texture_sweep_count % TEXTURE_SWEEP_COUNT] = texture_frame;
	texture_sweep_count++;
	for (index = 0; index < TEXTURE_BUCKET_COUNT; index++)
	{
		struct texture_entry **link = &texture_buckets[index];

		while (*link)
		{
			struct texture_entry *entry = *link;

			if (texture_frame - entry->last_used_frame > texture_frame - idle_since
				)
			{
				*link = entry->next;
				glDeleteTextures(1, &entry->texture);
				if (entry->hud_upscale)
					hud_hires_upscale_release(entry->hud_upscale);
				xgpu_gl_state_invalidate();
				texture_drop_serial++;
				texture_lookup_serial++;
				free(entry);
			}
			else
			{
				link = &entry->next;
			}
		}
	}
}

#if defined(HALO_ANDROID) || defined(HALO_WEB)
/* (android_ce_texture_cache.c asks the renderer to let go of a header's GL texture and its binds: this renderer's texture
cache has none of that residency, nothing is ever resident, so there is nothing to let go of; the Vulkan guest's
xbox_textures_vk.c has the real ones) */
void android_ce_texture_gpu_forget(const void *resource)
{
	(void)resource;
}

void android_ce_texture_unbind(const void *resource)
{
	(void)resource;
}
#endif
