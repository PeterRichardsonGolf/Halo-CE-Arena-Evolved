/*
HOST_DK_SHADOW.INL

Modern Dynamic Shadows' cubes for the deko3d renderer (port/switch/guest/modern_shadows_dk.c, dk_commands.h's
DK_COMMAND_SHADOW_*), included by host_dk.c, whose state it shares: each shadowed light's depth around it, drawn from its
casters as the OpenGL renderer draws them (port/linux/src/modern_shadows_gl.c) and as the Vulkan renderer does
(port/android/host/host_vk_shadow.c), and read by the world's receivers (DK_BINDING_SHADOW0 and 1 of the pixel stage).

A light slot has two cubes: the world's, and the first-person view's. A cube is a cubemap image of reversed 32-bit
floating depth in a memory block of its own, with an image descriptor slot to be sampled by; made the first time its
slot is drawn, at the size the command asks for, and let go (once the GPU is done with it) when the size changes or at
DK_COMMAND_SHADOW_RESET. Each face is cleared and drawn as a depth target of its own, an empty face already clear left as
it is. The casters' shaders are the Vulkan renderer's GLSL with UAM's bindings, compiled here once; their meshes and
bones are guest memory (or the host's copies of it), their constants a uniform buffer written by the command stream.

Drawing a cube leaves the queue's targets, shaders, uniform buffers, vertex format and textures not the game's: they are
put back at the next draw (the dirty flags), the targets at once.
*/

/* (the game's header: its prototypes name a struct the host has no use for) */
struct rasterizer_light_submit_parameters;
#include "../../linux/include/modern_shadow_casters.h"

#include <stddef.h>

#define SHADOW_CUBES (DK_SHADOW_SLOTS * 2)
/* cubes let go and waiting for the GPU */
#define SHADOW_GRAVEYARD 64

struct shadow_cube
{
	DkMemBlock memory;
	DkImage image;
	uint32_t slot;
	int made;
	/* drawn, so sampled; and the faces known to hold nothing */
	int drawn;
	unsigned clear_faces;
};

struct shadow_caster_constants
{
	float light[4];
	float uv_transform[8];
	int32_t face, alpha_test, bone_base, unused;
};

static struct
{
	struct shadow_cube cubes[SHADOW_CUBES];
	uint32_t size;
	int failed;
	uint32_t receiver[2];
	int receiver_dirty;
	struct
	{
		DkMemBlock memory;
		uint32_t slot;
		uint32_t serial;
	} graveyard[SHADOW_GRAVEYARD];
	uint32_t graveyard_count;
	/* the casters' shaders, in code memory of their own, and their constants' uniform buffer */
	DkMemBlock code_memory, uniform_memory;
	DkShader shaders[2];
	int shaders_tried, shaders_made;
	uint32_t alpha_sampler;
	int said_problem;
} shadow;

static void shadow_problem(const char *what)
{
	if (shadow.said_problem < 4)
	{
		shadow.said_problem++;
		host_logf(HOST_LOG_ERROR, "deko3d: Modern Dynamic Shadows: %s", what);
	}
}

/* ---------- the cubes */

/* the blocks and slots of cubes let go whose submissions the GPU has finished */
static void shadow_graveyard_collect(void)
{
	uint32_t retired = host_dk_retired();
	uint32_t index, kept = 0;

	for (index = 0; index < shadow.graveyard_count; index++)
	{
		if (shadow.graveyard[index].serial > retired)
		{
			shadow.graveyard[kept++] = shadow.graveyard[index];
			continue;
		}
		dkMemBlockDestroy(shadow.graveyard[index].memory);
		if (tex.slots_free_count < IMAGE_SLOTS)
		{
			slot_unclaim(shadow.graveyard[index].slot);
			tex.slots_free[tex.slots_free_count++] = shadow.graveyard[index].slot;
		}
	}
	shadow.graveyard_count = kept;
}

static void shadow_cube_retire(struct shadow_cube *cube)
{
	if (!cube->made)
		return;
	if (shadow.graveyard_count == SHADOW_GRAVEYARD)
	{
		queue_wait_idle();
		shadow_graveyard_collect();
	}
	if (shadow.graveyard_count < SHADOW_GRAVEYARD)
	{
		shadow.graveyard[shadow.graveyard_count].memory = cube->memory;
		shadow.graveyard[shadow.graveyard_count].slot = cube->slot;
		shadow.graveyard[shadow.graveyard_count].serial = dk.serial;
		shadow.graveyard_count++;
	}
	memset(cube, 0, sizeof(*cube));
}

static void shadow_cubes_release(void)
{
	int index;

	for (index = 0; index < SHADOW_CUBES; index++)
		shadow_cube_retire(&shadow.cubes[index]);
	shadow.failed = 0;
}

static int shadow_cube_make(struct shadow_cube *cube)
{
	DkImageLayoutMaker maker;
	DkImageLayout layout;
	DkImageView view;
	DkImageDescriptor *descriptors;
	uint32_t size, alignment, offset;
	DkGpuAddr gpu;

	if (cube->made)
		return 1;
	if (shadow.failed || !tex.image_descriptors)
		return 0;
	dkImageLayoutMakerDefaults(&maker, dk.device);
	maker.type = DkImageType_Cubemap;
	maker.flags = DkImageFlags_UsageRender;
	maker.format = DkImageFormat_ZF32;
	maker.dimensions[0] = maker.dimensions[1] = shadow.size;
	maker.dimensions[2] = 6;
	dkImageLayoutInitialize(&layout, &maker);
	size = (uint32_t)dkImageLayoutGetSize(&layout);
	alignment = dkImageLayoutGetAlignment(&layout);
	cube->memory = memory_block(size + alignment, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image, NULL);
	if (!cube->memory || !slot_take(&cube->slot))
	{
		if (cube->memory)
			dkMemBlockDestroy(cube->memory);
		memset(cube, 0, sizeof(*cube));
		host_logf(HOST_LOG_WARN, "deko3d: a %ux%u shadow cube could not be made: Modern Dynamic Shadows are not drawn "
			"until the next map", (unsigned)shadow.size, (unsigned)shadow.size);
		shadow.failed = 1;
		return 0;
	}
	gpu = dkMemBlockGetGpuAddr(cube->memory);
	offset = (uint32_t)(((gpu + alignment - 1) & ~(DkGpuAddr)(alignment - 1)) - gpu);
	dkImageInitialize(&cube->image, &layout, cube->memory, offset);
	slot_claim(cube->slot, SLOT_OWNER_DUMMY);
	descriptors = (DkImageDescriptor *)dkMemBlockGetCpuAddr(tex.image_descriptors);
	dkImageViewDefaults(&view, &cube->image);
	dkImageDescriptorInitialize(&descriptors[cube->slot], &view, false, false);
	barrier(DkBarrier_None, DkInvalidateFlags_Descriptors);
	cube->made = 1;
	cube->drawn = 0;
	cube->clear_faces = 0;
	return 1;
}

/* DK_COMMAND_SHADOW_RESET */
static void shadow_reset_receive(void)
{
	shadow_cubes_release();
	shadow.size = 0;
	/* (the receivers' ids stay: the guest tells them only when they change) */
}

/* DK_COMMAND_SHADOW_RECEIVER */
static void shadow_receiver_receive(const struct dk_command_shadow_receiver *command)
{
	shadow.receiver[0] = command->cubes[0];
	shadow.receiver[1] = command->cubes[1];
	shadow.receiver_dirty = 1;
}

/* the receivers' cubes bound for the draws after (textures_apply, when the stages are bound) */
static void shadow_receivers_bind(void)
{
	DkResHandle handles[2];
	int index;

	if (!shadow.receiver[0] && !shadow.receiver[1])
		return;
	for (index = 0; index < 2; index++)
	{
		uint32_t id = shadow.receiver[index];
		const struct shadow_cube *cube = id >= 1 && id <= SHADOW_CUBES ? &shadow.cubes[id - 1] : NULL;

		/* (a cube not drawn reads nothing it should: the 2D dummy, which a receiver whose light has no cube does not
		read; one whose light has would have been drawn first) */
		if (!cube || !cube->made || !cube->drawn)
			cube = NULL;
		if (!cube)
		{
			dummy_make();
			handles[index] = dkMakeTextureHandle(tex.dummy.slot, shadow.alpha_sampler);
		}
		else
			handles[index] = dkMakeTextureHandle(cube->slot, shadow.alpha_sampler);
	}
	dkCmdBufBindTextures(dk.commands, DkStage_Fragment, DK_BINDING_SHADOW0, handles, 2);
	shadow.receiver_dirty = 0;
}

/* textures_apply: the cubes bound again with the stages, or when they change */
static void shadow_receivers_apply(int stages_bound)
{
	if (stages_bound || shadow.receiver_dirty)
		shadow_receivers_bind();
}

/* ---------- the casters' shaders */

/* the Vulkan renderer's GLSL with UAM's bindings: no sets, and the push constants a uniform buffer */
static char *shadow_glsl_for_uam(const char *glsl)
{
	static const char *const from[] = { "layout(push_constant) uniform caster", "set=0, binding=0", "set=1, binding=0" };
	static const char *const to[] = { "layout(std140, binding=0) uniform caster", "binding=0", "binding=0" };
	size_t length = strlen(glsl);
	char *text = malloc(length * 2 + 64);
	unsigned index;

	if (!text)
		return NULL;
	strcpy(text, glsl);
	for (index = 0; index < 3; index++)
	{
		char *at = strstr(text, from[index]);

		if (at)
		{
			size_t from_length = strlen(from[index]), to_length = strlen(to[index]);

			memmove(at + to_length, at + from_length, strlen(at + from_length) + 1);
			memcpy(at, to[index], to_length);
		}
	}
	return text;
}

#define SHADOW_CODE_SIZE (64 * 1024)

static int shadow_shaders_make(void)
{
	uint32_t used = 0;
	int stage;

	if (shadow.shaders_made || shadow.shaders_tried)
		return shadow.shaders_made;
	shadow.shaders_tried = 1;
	shadow.code_memory = memory_block(SHADOW_CODE_SIZE, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached |
		DkMemBlockFlags_Code, NULL);
	shadow.uniform_memory = memory_block(DK_UNIFORM_BUF_ALIGNMENT, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached,
		NULL);
	if (!shadow.code_memory || !shadow.uniform_memory)
	{
		shadow_problem("no memory for the casters' shaders");
		return 0;
	}
	for (stage = 0; stage < 2; stage++)
	{
		char *glsl = shadow_glsl_for_uam(stage ? modern_shadow_caster_fragment_glsl() : modern_shadow_caster_vertex_glsl());
		void *dksh = NULL;
		size_t dksh_size = 0;
		struct
		{
			uint32_t magic, header_size, control_size, code_size, programs_offset, program_count;
		} header;
		DkShaderMaker maker;

		if (!glsl || !host_dk_compile_glsl(stage, glsl, &dksh, &dksh_size) || !dksh || dksh_size < sizeof(header))
		{
			free(glsl);
			free(dksh);
			shadow_problem("a caster shader did not compile (the shader log says why); no cube is drawn");
			return 0;
		}
		free(glsl);
		memcpy(&header, dksh, sizeof(header));
		used = (used + DK_SHADER_CODE_ALIGNMENT - 1) & ~(DK_SHADER_CODE_ALIGNMENT - 1);
		if (header.magic != 0x48534b44 || header.control_size + header.code_size > dksh_size ||
			used + header.code_size > SHADOW_CODE_SIZE - DK_SHADER_CODE_UNUSABLE_SIZE)
		{
			free(dksh);
			shadow_problem("a caster shader is not a DKSH that fits");
			return 0;
		}
		memcpy((unsigned char *)dkMemBlockGetCpuAddr(shadow.code_memory) + used,
			(const unsigned char *)dksh + header.control_size, header.code_size);
		dkShaderMakerDefaults(&maker, shadow.code_memory, used);
		maker.control = dksh;
		dkShaderInitialize(&shadow.shaders[stage], &maker);
		used += header.code_size;
		free(dksh);
		if (!dkShaderIsValid(&shadow.shaders[stage]))
		{
			shadow_problem("a caster shader is not valid");
			return 0;
		}
	}
	shadow.shaders_made = 1;
	return 1;
}

/* ---------- drawing a light's cubes */

/* the game's targets bound again, and what the queue had for its draws marked to be put back at the next */
static void shadow_game_state_restore(void)
{
	DkImageView color_view, depth_view;
	DkImageView const *colors[1] = { &color_view };

	if (dk.color)
		dkImageViewDefaults(&color_view, &dk.color->image);
	if (dk.depth)
		dkImageViewDefaults(&depth_view, &dk.depth->image);
	if (dk.color || dk.depth)
		dkCmdBufBindRenderTargets(dk.commands, colors, dk.color ? 1 : 0, dk.depth ? &depth_view : NULL);
	dk.state_dirty = 1;
	dk.shaders_dirty = 1;
	dk.format_dirty = 1;
	dk.uniforms_bound = 0;
	tex.stages_dirty = 1;
	shadow.receiver_dirty = 1;
}

/* a face of a cube: cleared where it held something (or was never written), and the view's draws that touch it drawn */
static void shadow_face_draw(struct shadow_cube *cube, int face, const struct dk_command_shadow_cube *light, uint32_t view,
	DkGpuAddr bones_gpu, uint32_t bones_size, float bias)
{
	struct shadow_caster_constants constants;
	DkImageView target;
	DkViewport viewport = { 0.0f, 0.0f, (float)shadow.size, (float)shadow.size, 0.0f, 1.0f };
	DkScissor scissor = { 0, 0, shadow.size, shadow.size };
	uint32_t index, drawn = 0, last_alpha = UINT32_MAX;
	unsigned bit = 1u << face;
	int any = 0;

	for (index = 0; index < light->count; index++)
	{
		if ((light->draws[index].views & view) && (light->draws[index].faces & bit))
			any = 1;
	}
	if (!any && (cube->clear_faces & bit))
		return;
	dkImageViewDefaults(&target, &cube->image);
	target.type = DkImageType_2D;
	target.layerOffset = (uint16_t)face;
	target.layerCount = 1;
	dkCmdBufBindRenderTargets(dk.commands, NULL, 0, &target);
	dkCmdBufSetViewports(dk.commands, 0, &viewport, 1);
	dkCmdBufSetScissors(dk.commands, 0, &scissor, 1);
	dkCmdBufClearDepthStencil(dk.commands, true, 0.0f, 0, 0);
	if (any)
	{
		dkCmdBufSetDepthBias(dk.commands, 0.0f, 0.0f, bias);
		dkCmdBufBindStorageBuffer(dk.commands, DkStage_Vertex, 0, bones_gpu, bones_size);
		memcpy(constants.light, light->light, sizeof(constants.light));
		constants.face = face;
		constants.unused = 0;
		for (index = 0; index < light->count; index++)
		{
			const struct dk_shadow_draw *draw = &light->draws[index];
			DkGpuAddr mesh;
			DkBufExtents extents;

			if (!(draw->views & view) || !(draw->faces & bit))
				continue;
			if (draw->index_offset + (uint64_t)draw->index_count * 2 > draw->mesh_size)
				continue;
			mesh = range_read((const void *)(uintptr_t)draw->mesh, draw->mesh_size);
			if (!mesh || !gpu_range_known(mesh, draw->mesh_size))
				continue;
			if (draw->alpha != last_alpha)
			{
				const struct texture *texture = draw->alpha && draw->alpha < DK_TEXTURE_LIMIT &&
					tex.table[draw->alpha].present && tex.table[draw->alpha].kind == DK_TEXTURE_2D ?
					&tex.table[draw->alpha] : &tex.dummy;

				if (!texture->present)
					continue;
				dkCmdBufBindTexture(dk.commands, DkStage_Fragment, 0, dkMakeTextureHandle(texture->slot, shadow.alpha_sampler));
				last_alpha = draw->alpha;
			}
			memcpy(constants.uv_transform, draw->uv_transform, sizeof(constants.uv_transform));
			constants.alpha_test = draw->alpha != 0;
			constants.bone_base = (int32_t)draw->bone_base;
			dkCmdBufPushConstants(dk.commands, dkMemBlockGetGpuAddr(shadow.uniform_memory), DK_UNIFORM_BUF_ALIGNMENT, 0,
				sizeof(constants), &constants);
			extents.addr = mesh;
			extents.size = draw->index_offset;
			dkCmdBufBindVtxBuffers(dk.commands, 0, &extents, 1);
			dkCmdBufBindIdxBuffer(dk.commands, DkIdxFormat_Uint16, mesh + draw->index_offset);
			dkCmdBufDrawIndexed(dk.commands, DkPrimitive_Triangles, draw->index_count, 1, 0, 0, 0);
			drawn++;
		}
	}
	if (drawn)
		cube->clear_faces &= ~bit;
	else
		cube->clear_faces |= bit;
}

/* DK_COMMAND_SHADOW_CUBE */
static void shadow_cube_receive(const struct dk_command_shadow_cube *light, uint32_t size)
{
	static const DkVtxAttribState attributes[4] = {
		{ 0, 0, offsetof(struct modern_shadow_vertex, position), DkVtxAttribSize_3x32, DkVtxAttribType_Float, 0 },
		{ 0, 0, offsetof(struct modern_shadow_vertex, nodes), DkVtxAttribSize_2x32, DkVtxAttribType_Float, 0 },
		{ 0, 0, offsetof(struct modern_shadow_vertex, weight), DkVtxAttribSize_1x32, DkVtxAttribType_Float, 0 },
		{ 0, 0, offsetof(struct modern_shadow_vertex, uv), DkVtxAttribSize_2x32, DkVtxAttribType_Float, 0 },
	};
	static const DkVtxBufferState buffer = { sizeof(struct modern_shadow_vertex), 0 };
	const DkShader *shaders[2];
	DkRasterizerState rasterizer;
	DkColorState color;
	DkColorWriteState color_write;
	DkDepthStencilState depth_stencil;
	DkGpuAddr bones_gpu;
	uint32_t bones_size;
	float bias = 0.0f;
	int view, face;

	if (size < sizeof(*light) || light->count > (size - sizeof(*light)) / sizeof(light->draws[0]) ||
		light->slot >= DK_SHADOW_SLOTS || light->size < 16 || light->size > 2048 || !tex.sampler_descriptors)
		return;
	shadow_graveyard_collect();
	if (light->size != shadow.size)
	{
		shadow_cubes_release();
		shadow.size = light->size;
	}
	if (!shadow_shaders_make())
		return;
	if (!shadow_cube_make(&shadow.cubes[light->slot * 2]) ||
		(light->view_map && !shadow_cube_make(&shadow.cubes[light->slot * 2 + 1])))
		return;
	bones_size = (light->bone_count ? light->bone_count : 1) * 16 * sizeof(float);
	bones_gpu = range_read((const void *)(uintptr_t)light->bones, bones_size);
	if (!bones_gpu || !gpu_range_known(bones_gpu, bones_size))
	{
		shadow_problem("a light's poses could not be read");
		return;
	}
	if (!shadow.alpha_sampler)
	{
		struct dk_sampler sampler;

		memset(&sampler, 0, sizeof(sampler));
		sampler.min_linear = sampler.mag_linear = 1;
		sampler.mip_filter = DK_MIP_LINEAR;
		sampler.wrap[0] = sampler.wrap[1] = sampler.wrap[2] = DK_WRAP_REPEAT;
		sampler.anisotropy = 1.0f;
		shadow.alpha_sampler = sampler_slot(&sampler);
	}
	/* Half a raster subpixel of slope compensates for steep depth gradients under a settled grenade (the Maxwell's 8
	subpixel bits). Negative moves casters away in reversed Z (modern_shadows_gl.c's ground_slope) */
	if (light->ground_bias != 0.0f)
		bias = -0.5f / 256.0f;
	if (!tex.descriptors_bound)
	{
		dkCmdBufBindImageDescriptorSet(dk.commands, tex.image_descriptors_gpu, IMAGE_SLOTS);
		dkCmdBufBindSamplerDescriptorSet(dk.commands, tex.sampler_descriptors_gpu, SAMPLER_SLOTS);
		tex.descriptors_bound = 1;
	}
	dummy_make();
	/* (texels written since the last barrier made visible, and the receivers' reads of these cubes done) */
	textures_fence(0);
	barrier(DkBarrier_Fragments, DkInvalidateFlags_Image);
	shaders[0] = &shadow.shaders[0];
	shaders[1] = &shadow.shaders[1];
	dkCmdBufBindShaders(dk.commands, DkStageFlag_GraphicsMask, shaders, 2);
	dkCmdBufBindUniformBuffer(dk.commands, DkStage_Vertex, 0, dkMemBlockGetGpuAddr(shadow.uniform_memory),
		DK_UNIFORM_BUF_ALIGNMENT);
	dkCmdBufBindUniformBuffer(dk.commands, DkStage_Fragment, 0, dkMemBlockGetGpuAddr(shadow.uniform_memory),
		DK_UNIFORM_BUF_ALIGNMENT);
	dkCmdBufBindVtxAttribState(dk.commands, attributes, 4);
	dkCmdBufBindVtxBufferState(dk.commands, &buffer, 1);
	dkRasterizerStateDefaults(&rasterizer);
	rasterizer.cullMode = DkFace_None;
	rasterizer.depthBiasEnableMask = DkPolygonFlag_Fill;
	dkCmdBufBindRasterizerState(dk.commands, &rasterizer);
	dkColorStateDefaults(&color);
	dkCmdBufBindColorState(dk.commands, &color);
	dkColorWriteStateDefaults(&color_write);
	dkColorWriteStateSetMask(&color_write, 0, 0);
	dkCmdBufBindColorWriteState(dk.commands, &color_write);
	/* Reversed floating-point depth keeps distant precision: cleared to 0, nearer is greater */
	dkDepthStencilStateDefaults(&depth_stencil);
	depth_stencil.depthTestEnable = 1;
	depth_stencil.depthWriteEnable = 1;
	depth_stencil.depthCompareOp = DkCompareOp_Greater;
	dkCmdBufBindDepthStencilState(dk.commands, &depth_stencil);
	for (view = 0; view < (light->view_map ? 2 : 1); view++)
	{
		struct shadow_cube *cube = &shadow.cubes[light->slot * 2 + view];

		if (!cube->drawn)
			cube->clear_faces = 0;
		for (face = 0; face < 6; face++)
			shadow_face_draw(cube, face, light, view ? MODERN_SHADOW_VIEW : MODERN_SHADOW_WORLD, bones_gpu, bones_size, bias);
		cube->drawn = 1;
	}
	/* (the faces' depth made visible to the receivers that sample them) */
	barrier(DkBarrier_Fragments, DkInvalidateFlags_Image);
	shadow_game_state_restore();
	dk.recorded = 1;
	tex.draws_unfenced = 1;
}
