/*
MODERN_SHADOWS_VK.C

Modern Dynamic Shadows' renderer half for the Vulkan renderer (port/android/guest/d3d8_vk.c), in place of the OpenGL
renderer's port/linux/src/modern_shadows_gl.c: the shadowed lights' cube maps. The game's half
(port/linux/game/modern_shadows.c) chooses up to MODERN_SHADOW_LIGHTS lights a view and hands their casters here; each
light's casters go to the host in one command (VK_COMMAND_SHADOW_CUBE, vk_commands.h), which draws them into the slot's
cubes (port/android/host/host_vk_shadow.c), and the receivers' draws read those (d3d8_vk.c's draw_shaders, the pixel
shaders of nv2a_psh_vk.c).

What the OpenGL renderer also draws - the sun's, the fixtures', the flashlight's and the environmental object shadows,
with their scene depth copies and full-screen receiver passes - is not drawn here: those functions answer as a renderer
without the resources does, and the game keeps the stock shadows there (modern_shadows_renderer_available).

The casters' meshes are static buffers of the host's (host_vk_static_make, as the game's own geometry), made as the game
first draws them and let go at a BSP change; their poses go in the command's data at each light.
*/

#include "xgpu.h"
#include "port_config.h"
#include "vk_device.h"
#include "modern_shadows.h"
#include "modern_shadow_casters.h"
#include "cseries/errors.h"

#include <stdlib.h>
#include <string.h>

uint32_t host_vk_static_make(uint32_t address, uint32_t size);

enum
{
	SHADOW_MESHES = 2048,
	SHADOW_DRAWS = 256,
	SHADOW_BYTES = 32 * 1024 * 1024,
	/* the matrices a light's casters may have in all (the GL renderer's 256 draws of 64 bones at most) */
	SHADOW_BONES = SHADOW_DRAWS * MODERN_SHADOW_NODES,
};

static struct shadow_mesh
{
	/* the static buffer: the vertices, then the indices at index_offset */
	uint32_t id;
	uint32_t index_offset, index_count;
	int model;
	struct modern_shadow_bounds bounds;
} meshes[SHADOW_MESHES];
static int mesh_count, mesh_bytes;

static struct shadow_map
{
	float light[4];
	int valid, view_map;
} maps[MODERN_SHADOW_LIGHTS];

/* the light being drawn */
static struct
{
	int drawing, failed, slot, soft;
	int count, bone_count;
	struct vk_shadow_draw draws[SHADOW_DRAWS];
	/* (the previous draw's poses, which the next shares when they are the same: a model's parts) */
	int last_nodes, last_base;
} pass;
static float bones[SHADOW_BONES * 16];
static int soft_filter;
/* the cube size the host has: a change lets the old ones go first */
static int cube_size;

/* display.shadow_resolution, as a cube's side: at most 1024 on a phone or the Switch (six faces of 32-bit depth, two
cubes a light), 2048 on a Mac */
static int cube_size_choose(void)
{
	long resolution = config_integer("display.shadow_resolution");
#ifdef HALO_MACOS
	long most = 2048;
#else
	long most = 1024;
#endif
	int size = 128;

	while (size * 2 <= resolution && size * 2 <= most)
		size *= 2;
	return size;
}

int modern_shadows_renderer_available(void)
{
	return MODERN_SHADOWS_LIGHTS;
}

/* (the cubes are made as a light first needs them, by the host) */
void modern_shadow_preload(int sunlight, int distant_sun, int fixtures, long sun_detail_range, int cheaper_filter)
{
	(void)sunlight;
	(void)distant_sun;
	(void)fixtures;
	(void)sun_detail_range;
	(void)cheaper_filter;
}

int modern_shadow_begin(int slot, const float position[3], float radius, int soft)
{
	int size;

	if (slot < 0 || slot >= MODERN_SHADOW_LIGHTS || pass.drawing || !(radius > 0.01f))
		return 0;
	size = cube_size_choose();
	if (size != cube_size)
	{
		int index;

		/* (every cube goes: the host makes them again at the new size) */
		if (cube_size)
			vk_stream_command(VK_COMMAND_SHADOW_RESET, sizeof(struct vk_command_shadow_reset));
		for (index = 0; index < MODERN_SHADOW_LIGHTS; index++)
			maps[index].valid = 0;
		cube_size = size;
	}
	maps[slot].valid = 0;
	memcpy(maps[slot].light, position, 3 * sizeof(float));
	maps[slot].light[3] = radius;
	pass.drawing = 1;
	pass.failed = 0;
	pass.slot = slot;
	pass.soft = soft;
	pass.count = pass.bone_count = 0;
	pass.last_nodes = 0;
	soft_filter = soft;
	return 1;
}

int modern_shadow_mesh_create(const struct modern_shadow_vertex *vertices, int vertex_count,
	const unsigned short *indices, int index_count, int model)
{
	struct shadow_mesh *mesh;
	unsigned long vertex_bytes, size;
	unsigned char *bytes;
	int index;

	if (!pass.drawing || vertex_count < 1 || vertex_count > 65536 || index_count < 1 || index_count > 196608 ||
		mesh_count == SHADOW_MESHES)
		return 0;
	vertex_bytes = (unsigned long)vertex_count * sizeof(*vertices);
	size = vertex_bytes + (((unsigned long)index_count * sizeof(*indices) + 3) & ~3UL);
	if (size > (unsigned long)(SHADOW_BYTES - mesh_bytes))
		return 0;
	for (index = 0; index < index_count; index++)
		if (indices[index] >= vertex_count)
			return 0;
	bytes = malloc(size);
	if (!bytes)
		return 0;
	memcpy(bytes, vertices, vertex_bytes);
	memset(bytes + vertex_bytes, 0, size - vertex_bytes);
	memcpy(bytes + vertex_bytes, indices, (unsigned long)index_count * sizeof(*indices));
	mesh = &meshes[mesh_count];
	memset(mesh, 0, sizeof(*mesh));
	/* (the host copies the bytes during the call) */
	mesh->id = host_vk_static_make((uint32_t)(uintptr_t)bytes, (uint32_t)size);
	free(bytes);
	if (!mesh->id)
	{
		pass.failed = 1;
		error(_error_silent, "modern shadows: a caster mesh of %lu bytes could not be made a static buffer", size);
		return 0;
	}
	mesh->index_offset = (uint32_t)vertex_bytes;
	mesh->index_count = (uint32_t)index_count;
	mesh->model = model;
	modern_shadow_mesh_bounds(&mesh->bounds, vertices, vertex_count);
	mesh_bytes += (int)size;
	return ++mesh_count;
}

int modern_shadow_draw(int mesh, const float *matrices, int node_count, const void *alpha_texture,
	const float uv_transform[8], int views, float camouflage)
{
	/* (camouflage fades the shadow on OpenGL alone: drawn whole here) */
	struct vk_shadow_draw *draw;
	int faces;
	uint32_t alpha = 0;

	if (mesh < 1 || mesh > mesh_count || node_count < 1 || node_count > MODERN_SHADOW_NODES || pass.count == SHADOW_DRAWS ||
		!pass.drawing || views < 1 || views > MODERN_SHADOW_BOTH)
	{
		pass.failed = 1;
		return 0;
	}
	faces = modern_shadow_mesh_faces(&meshes[mesh - 1].bounds, matrices, node_count, maps[pass.slot].light);
	if (!faces)
		return 1;
	if (alpha_texture)
	{
		struct xgpu_texture_description description;
		int kind = 0;

		alpha = vk_texture_get((const DWORD *)alpha_texture, NULL, &kind, &description);
		if (!alpha || kind != VK_IMAGE_2D)
		{
			static int said;

			if (said++ < 8)
				error(_error_silent, "modern shadows: a cutout caster's texture is not a 2D image (id %u, kind %d): its "
					"light is not drawn", (unsigned)alpha, kind);
			pass.failed = 1;
			return 0;
		}
	}
	draw = &pass.draws[pass.count];
	memset(draw, 0, sizeof(*draw));
	draw->mesh.id = meshes[mesh - 1].id;
	draw->mesh.offset = 0;
	draw->index_offset = meshes[mesh - 1].index_offset;
	draw->index_count = meshes[mesh - 1].index_count;
	draw->alpha = alpha;
	memcpy(draw->uv_transform, uv_transform, sizeof(draw->uv_transform));
	draw->faces = (uint32_t)faces;
	draw->views = (uint32_t)views;
	/* a model's parts share their poses: the previous draw's when they are the same */
	if (pass.last_nodes == node_count &&
		!memcmp(&bones[pass.last_base * 16], matrices, (size_t)node_count * 16 * sizeof(float)))
		draw->bone_base = (uint32_t)pass.last_base;
	else
	{
		if (pass.bone_count + node_count > SHADOW_BONES)
		{
			pass.failed = 1;
			return 0;
		}
		memcpy(&bones[pass.bone_count * 16], matrices, (size_t)node_count * 16 * sizeof(float));
		draw->bone_base = (uint32_t)pass.bone_count;
		pass.last_base = pass.bone_count;
		pass.last_nodes = node_count;
		pass.bone_count += node_count;
	}
	pass.count++;
	return 1;
}

/* view_receiver: whether the first-person weapon takes this light (without it, no map of its own) */
int modern_shadow_end(int view_receiver)
{
	struct shadow_map *map = &maps[pass.slot];
	struct vk_command_shadow_cube *command;
	unsigned long size;
	uint32_t bones_id;
	int index;

	if (!pass.drawing)
		return 0;
	pass.drawing = 0;
	map->view_map = 0;
	if (pass.failed)
		return 0;
	for (index = 0; view_receiver && index < pass.count; index++)
	{
		if (pass.draws[index].views & MODERN_SHADOW_VIEW)
			map->view_map = 1;
	}
	/* (a light with no caster still has its cube: cleared, nothing blocks it) */
	bones_id = vk_data_put(bones, (unsigned long)(pass.bone_count ? pass.bone_count : 1) * 16 * sizeof(float));
	size = sizeof(*command) + (unsigned long)pass.count * sizeof(command->draws[0]);
	command = vk_stream_command(VK_COMMAND_SHADOW_CUBE, size);
	command->slot = (uint32_t)pass.slot;
	command->size = (uint32_t)cube_size;
	memcpy(command->light, map->light, sizeof(command->light));
	/* (no slope for a settled grenade's light, as modern_shadows_gl.c has none now) */
	command->ground_bias = 0.0f;
	command->view_map = (uint32_t)map->view_map;
	command->bones.id = bones_id;
	command->bones.offset = 0;
	command->bone_count = (uint32_t)pass.bone_count;
	command->count = (uint32_t)pass.count;
	memcpy(command->draws, pass.draws, (size_t)pass.count * sizeof(command->draws[0]));
	map->valid = 1;
	return 1;
}

void modern_shadow_clear_draws(void)
{
	int index;

	for (index = 0; index < MODERN_SHADOW_LIGHTS; index++)
		maps[index].valid = 0;
	pass.count = 0;
}

static void dispose_shadow_meshes(void)
{
	int index;

	for (index = 0; index < mesh_count; index++)
	{
		struct vk_command_static_free *command = vk_stream_command(VK_COMMAND_STATIC_FREE, sizeof(*command));

		command->id = meshes[index].id;
	}
	memset(meshes, 0, sizeof(meshes[0]) * (size_t)mesh_count);
	mesh_count = mesh_bytes = 0;
	pass.count = 0;
}

void modern_shadow_change_bsp(void)
{
	/* This hook runs between windows. No mesh belongs to the next BSP. */
	dispose_shadow_meshes();
	modern_shadow_clear_draws();
}

void modern_shadow_dispose(void)
{
	pass.drawing = 0;
	dispose_shadow_meshes();
	modern_shadow_clear_draws();
	if (cube_size)
		vk_stream_command(VK_COMMAND_SHADOW_RESET, sizeof(struct vk_command_shadow_reset));
	cube_size = 0;
}

/* ---------- the receivers (d3d8_vk.c)

The cubes a receiver's draw reads, and its pixel parameters' modern_lights and modern: as modern_shadows_gl.c's
modern_shadow_bind. 0 when neither slot has a cube (the draw is then not a receiver). */

int modern_shadows_vk_receiver(float lights[2][4], float parameters[4], uint32_t cubes[2])
{
	int slot, enabled = 0;

	memset(lights, 0, 2 * 4 * sizeof(float));
	memset(parameters, 0, 4 * sizeof(float));
	cubes[0] = cubes[1] = 0;
	for (slot = 0; slot < 2; slot++)
	{
		int index = modern_shadows_map(slot);
		int view;

		if (index < 0 || index >= MODERN_SHADOW_LIGHTS || !maps[index].valid)
			continue;
		view = maps[index].view_map && modern_shadows_view_receiver() ? 1 : 0;
		enabled |= 1 << slot;
		memcpy(lights[slot], maps[index].light, sizeof(maps[index].light));
		cubes[slot] = 1 + (uint32_t)index * 2 + (uint32_t)view;
		parameters[slot] = 1.0f;
	}
	parameters[2] = soft_filter ? 1.0f : 0.0f;
	parameters[3] = modern_shadows_world_extent();
	/* (a slot with no cube does not read its binding, but has to have one) */
	if (enabled && !cubes[0])
		cubes[0] = cubes[1];
	if (enabled && !cubes[1])
		cubes[1] = cubes[0];
	return enabled;
}

/* ---------- what this renderer does not draw: the sun, fixtures, the flashlight and environmental object shadows

Each answers as the OpenGL renderer does when its resources are not there, and the game keeps the stock shadows. */

int modern_spot_mask(void) { return 0; }
int modern_spot_begin(int layer, const float frame[16], int cacheable) { (void)layer; (void)frame; (void)cacheable; return 0; }
int modern_spot_end(int complete) { (void)complete; return 0; }
void modern_spot_fit_objects(float crop[4]) { (void)crop; }
void modern_spot_publish(int slot, const float frame[16], const float origin[3], float emitting_area, const float color[4],
	const float crop[4], int soft)
{
	(void)slot; (void)frame; (void)origin; (void)emitting_area; (void)color; (void)crop; (void)soft;
}
void modern_spot_camera(const float camera[16], const float projection[16]) { (void)camera; (void)projection; }
void modern_spot_bsp(void) {}
void modern_spot_emit(struct xgpu_text *text, int early_coverage) { (void)text; (void)early_coverage; }

void modern_environment_model_clear(void) {}
int modern_environment_model_active(void) { return 0; }
int modern_environment_model_reuse(void) { return 0; }
int modern_environment_model_begin(const float frames[32], float radius, int soft) { (void)frames; (void)radius; (void)soft; return 0; }
void modern_environment_model_end(int complete, int mask) { (void)complete; (void)mask; }
void modern_environment_receivers(int enabled) { (void)enabled; }
int modern_environment_marking(void) { return 0; }
void modern_environment_window(void) {}
void modern_environment_dispose(void) {}
void modern_environment_invalidate_static(void) {}
int modern_environment_begin(const float frame[16], float radius, int soft) { (void)frame; (void)radius; (void)soft; return 0; }
int modern_environment_end(int complete, const float camera[16], const float projection[16], const float color[3], int handoff)
{
	(void)complete; (void)camera; (void)projection; (void)color; (void)handoff;
	return 0;
}

void modern_environment_sun_detail_caster(int eligible) { (void)eligible; }
float modern_environment_sun_outer_radius(float near_radius) { return near_radius; }
float modern_environment_sun_detail_radius(void) { return 12.f; }
float modern_environment_sun_contact_extent(float inner, float range) { (void)inner; (void)range; return 0.f; }
int modern_environment_sun_begin(const float frame[16], const float far_origin[3], float radius, const float region[16],
	const float detail[2], float *object_detail_radius, const float eye[3], const float close[3], const float contact[3],
	int reusable, int sky, int soft)
{
	(void)frame; (void)far_origin; (void)radius; (void)region; (void)detail; (void)object_detail_radius; (void)eye;
	(void)close; (void)contact; (void)reusable; (void)sky; (void)soft;
	return 0;
}
int modern_environment_sun_interior(const float frame[16], float radius) { (void)frame; (void)radius; return 0; }
void modern_environment_sun_surfaces(const unsigned char *owners, int tiles) { (void)owners; (void)tiles; }
int modern_environment_sun_static(int complete) { (void)complete; return 0; }
int modern_environment_sun_finish(int complete, const float color[3], float untinted_strength)
{
	(void)complete; (void)color; (void)untinted_strength;
	return 0;
}
int modern_environment_sun_project(const float camera[16], const float projection[16]) { (void)camera; (void)projection; return 0; }
void modern_environment_sun_model(int enabled) { (void)enabled; }
