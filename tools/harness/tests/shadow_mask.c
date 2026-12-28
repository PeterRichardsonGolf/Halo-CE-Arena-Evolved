#include "harness.h"

typedef unsigned int GLuint, GLenum, DWORD, D3DCOLOR;
typedef int BOOL;
struct xgpu_texture_description { unsigned long width, height, depth, format, linear, cube_map, hires; };
enum { GL_NO_ERROR, GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_A, GL_RED, GL_R8, GL_UNSIGNED_BYTE,
       GL_TEXTURE_MAX_LEVEL, GL_UNPACK_ALIGNMENT, D3DFMT_A8R8G8B8, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_3D };
static int generated, deleted, error, swizzle, base_only;
static const unsigned char coverage[] = {0, 127, 128, 254};
static int decode_level(const struct xgpu_texture_description *d, int level, const void *src,
	const void *palette, unsigned long *out)
{
	int i;
	CHECK(!level && !palette && src == coverage, "original immutable base level");
	for (i = 0; i < 4; i++) out[i] = ((unsigned long)coverage[i] << 24) | 0x123456;
	return TRUE;
}
static void glTexParameteri(int target, int name, int value)
{
	if (name == GL_TEXTURE_SWIZZLE_A) swizzle = value;
	if (name == GL_TEXTURE_MAX_LEVEL) base_only = value == 0;
}
static void glTexImage2D(int target, int level, int storage, int width, int height, int border,
	int channel, int type, const void *bytes)
{
	CHECK(target == GL_TEXTURE_2D && !level && storage == GL_R8 && width == 2 && height == 2 &&
		channel == GL_RED && type == GL_UNSIGNED_BYTE && swizzle == GL_RED && base_only,
		"normal alpha sampling from a single red channel");
	CHECK(!memcmp(bytes, coverage, sizeof(coverage)), "filter the exact alpha values, including both sides of the threshold");
}
static void glGenTextures(int n, GLuint *texture) { *texture = 10 + ++generated; }
static void glDeleteTextures(int n, GLuint *texture) { deleted += n; }
static int glGetError(void) { return error; }
#define glBindTexture(...) ((void)0)
#define glPixelStorei(...) ((void)0)
#define xgpu_gl_state_invalidate() ((void)0)
/* the registry's copy of MCC's texture (mcc_texture_bridge.c): the one header is known, with the format a case sets */
static DWORD header[5], copy[5];
static unsigned long registered_format;
static int mcc_texture_bridge_source(const DWORD *resource, const void **pixels, unsigned long *bytes,
	struct xgpu_texture_description *description, long *hud_asset)
{
	if (resource != header)
		return FALSE;
	memset(description, 0, sizeof(*description));
	description->width = description->height = 2;
	description->depth = 1;
	description->format = registered_format;
	*pixels = coverage;
	*bytes = 16;
	*hud_asset = NONE;
	return TRUE;
}
#define xgpu_texture_lookups_changed() ((void)0)
#define xgpu_mcc_texture_unbind(...) ((void)0)
static int decode_disposed __attribute__((unused));
static void xgpu_mcc_decode_dispose(void) { decode_disposed++; }
#include "under_test.inc"

int main(void)
{
	struct mcc_gl_texture *entry = calloc(1, sizeof(*entry));
	struct xgpu_texture_description description = { 2, 2, 1, D3DFMT_A8R8G8B8, 0, 0, 0 };

	entry->resource = header;
	entry->texture = 7;
	*mcc_gl_texture_link(header) = entry;
	/* (each case asks again: a texture is checked once, whatever the answer) */
	CHECK(xgpu_mcc_shadow_mask(header, 7) == 7 && entry->mask_checked && !generated, "unsupported format");
	registered_format = D3DFMT_A8R8G8B8;
	entry->mask_checked = FALSE;
	CHECK(xgpu_mcc_shadow_mask(copy, 7) == 7 && xgpu_mcc_shadow_mask(header, 8) == 8,
		"neither a copied header nor a substituted texture owns the pixels");
	CHECK(!xgpu_upload_shadow_mask(&description, coverage, 15), "short input");
	shadow_mask_bytes = 16 * 1024 * 1024;
	CHECK(xgpu_mcc_shadow_mask(header, 7) == 7 && !generated, "respect the map budget");
	shadow_mask_bytes = 0;
	entry->mask_checked = FALSE;
	error = 1;
	CHECK(xgpu_mcc_shadow_mask(header, 7) == 7 && deleted == 1, "failed upload falls back");
	CHECK(xgpu_mcc_shadow_mask(header, 7) == 7 && generated == 1, "no per-frame retry");
	error = 0;
	entry->mask_checked = FALSE;
	CHECK(xgpu_mcc_shadow_mask(header, 7) == 12 && xgpu_mcc_shadow_mask(header, 7) == 12 &&
		generated == 2 && shadow_mask_bytes == 4 && entry->texture == 7, "reuse a separate mask");
	xgpu_mcc_texture_forget(header);
	CHECK(!shadow_mask_bytes && deleted == 3 && !*mcc_gl_texture_link(header), "release both textures and reset on unload");
	return 0;
}
