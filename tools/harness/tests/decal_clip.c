/* Record the vertices the decals' batch hands to the immediate draw, in order. */
#include "harness.h"

typedef struct { real_vector3d n; real d; } real_plane3d;
struct render_frustum { real_plane3d world_planes[6]; boolean projection_valid; };
static struct { struct render_frustum frustum; struct { boolean mirrored; } camera; } global_window_parameters;
struct decal_vertex { real_point3d position; unsigned long texcoord; };
static struct { struct decal_vertex *vertices; short vertex_count; byte color[4]; } decal_batch[4];
static short decal_batch_count;
static struct { long batches, vertices; } decal_statistics;
enum { D3DPT_QUADLIST = 13 };
static int emitted, colors[16], draws;
static real last_x, last_u;

/* (each vertex of the draw is twelve floats: its position, its texture coordinates and its colour) */
static void D3DDevice_DrawVerticesImmediate(int type, unsigned long mask, float const *vertices, long count)
{
	long index;

	CHECK(type == D3DPT_QUADLIST && count > 0 && count % 4 == 0, "a draw of %ld vertices", count);
	draws++;
	for (index = 0; index < count; index++)
	{
		CHECK(emitted < 16, "extra vertices");
		colors[emitted++] = (int)(vertices[index * 12 + 8] * 255.0f + 0.5f);
		last_x = vertices[index * 12];
		last_u = vertices[index * 12 + 4];
	}
}

#include "under_test.inc"

int main(int argc, char **argv)
{
	struct decal_vertex vertices[3][4] = {0};
	real_plane3d *planes = global_window_parameters.frustum.world_planes;
	int expected[3] = {1, 1, 1};
	int i, j, n = 0, last;

	CHECK(argc == 2, "missing case");
	global_window_parameters.frustum.projection_valid = TRUE;
	planes[0].n.i = -1;
	planes[1].n.i = 1;
	planes[2].n.j = -1;
	planes[3].n.j = 1;
	for (i = 0; i < 4; ++i)
		planes[i].d = 1;
	for (i = 0; i < 3; ++i)
	{
		decal_batch[i].vertices = vertices[i];
		decal_batch[i].vertex_count = 4;
		decal_batch[i].color[0] = (byte)(10 + i);
		for (j = 0; j < 4; ++j)
		{
			vertices[i][j].position.x = 2;
			vertices[i][j].position.y = (j & 1) ? -0.5f : 0.5f;
			vertices[i][j].texcoord = (unsigned long)(4*i+j);
		}
	}
	if (!strcmp(argv[1], "mixed"))
	{
		for (j = 0; j < 4; ++j)
			vertices[1][j].position.x = 0;
		expected[0] = expected[2] = 0;
	}
	else if (!strcmp(argv[1], "offscreen"))
		expected[0] = expected[1] = expected[2] = 0;
	else if (!strcmp(argv[1], "edge"))
	{
		for (i = 0; i < 3; ++i)
			vertices[i][3].position.x = 1.001f;
	}
	else if (!strcmp(argv[1], "enclosing"))
	{
		for (i = 0; i < 3; ++i)
		{
			vertices[i][0].position.x = vertices[i][3].position.x = -2;
			for (j = 0; j < 4; ++j)
				vertices[i][j].position.y = (j < 2) ? 2 : -2;
		}
	}
	else if (!strcmp(argv[1], "mirror"))
		global_window_parameters.camera.mirrored = TRUE;
	else if (!strcmp(argv[1], "no-projection"))
		global_window_parameters.frustum.projection_valid = FALSE;
	else
		return 2;

	decal_batch_count = 3;
	rasterizer_decals_draw_batch();
	for (i = 0; i < 3; ++i)
		if (expected[i])
			for (j = 0; j < 4; ++j)
			{
				CHECK(colors[n] == 10+i, "decal order at vertex %d", n);
				++n;
			}
	CHECK(emitted == n && !decal_batch_count && draws == (n ? 1 : 0), "wrong count or unfinished batch");
	for (last = -1, i = 0; i < 3; ++i)
		if (expected[i])
			last = i;
	CHECK(last < 0 || (last_x == vertices[last][3].position.x && last_u == (4 * last + 3) / 32767.0f),
		"the last vertex was not the last drawn");
	return 0;
}
