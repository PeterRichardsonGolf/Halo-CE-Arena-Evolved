/*
HOST_VK_SHADOW.C

Modern Dynamic Shadows' cubes for the Vulkan renderer (port/android/guest/modern_shadows_vk.c, vk_commands.h's
VK_COMMAND_SHADOW_*): each shadowed light's depth around it, drawn from its casters as the OpenGL renderer draws them
(port/linux/src/modern_shadows_gl.c), and sampled by the receivers' draws (host_vk_draw.c's plasma set).

A light slot has two cubes: the world's, and the first-person view's (drawn only where the viewmodel casts too). A cube is
one image of six layers of reversed 32-bit depth (16-bit where the device cannot sample that), a view of each layer to
draw into and a cube view to sample; it is made the first time its slot is drawn, at the size the command asks for, and
kept until the size changes or VK_COMMAND_SHADOW_RESET. Each face is a rendering of its own, cleared the first time
nothing is drawn into it and left alone afterwards while it stays empty, as the OpenGL renderer's clear_faces. The casters
are one built-in pipeline: their meshes are static buffers, their bones a buffer in the frame's data (std430), the rest
push constants, and a cutout's texture a set of its own.

B.lock is held by every caller (host_vk_submit's).
*/

#include "host.h"
#include "host_vk.h"
/* (the game's header, port/linux/include: its prototypes name a struct the host has no use for) */
struct rasterizer_light_submit_parameters;
#include "../../linux/include/modern_shadow_casters.h"

#include <stddef.h>

#include <stdlib.h>
#include <string.h>

#define B host_vkb

#define CUBES (VK_SHADOW_SLOTS * 2)

struct cube
{
	VkImage image;
	VkDeviceMemory memory;
	VkImageView sampled;
	VkImageView faces[6];
	VkImageLayout layout;
	/* the faces known to hold nothing (cleared, nothing drawn since) */
	unsigned clear_faces;
};

static struct cube cubes[CUBES];
static uint32_t cube_size;
static VkFormat cube_format;
static int cubes_failed;

/* the cubes the receivers read (VK_COMMAND_SHADOW_RECEIVER) */
static uint32_t receiver_cubes[2];

/* the cubes let go in each frame slot, destroyed once its fence has passed */
static struct cube *graveyard[HOST_VK_FRAMES];
static unsigned graveyard_count[HOST_VK_FRAMES], graveyard_capacity[HOST_VK_FRAMES];

static struct
{
	VkDescriptorSetLayout bones_layout, alpha_layout;
	VkPipelineLayout layout;
	VkShaderModule vertex, fragment;
	VkPipeline pipeline;
	int tried;
} C;

struct caster_constants
{
	float light[4];
	float uv_transform[8];
	int32_t face, alpha_test, bone_base, unused;
};

/* ---------- the cubes */

static VkFormat format_choose(void)
{
	static const VkFormat candidates[] = { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D16_UNORM };
	unsigned index;

	for (index = 0; index < sizeof(candidates) / sizeof(candidates[0]); index++)
	{
		VkFormatProperties properties;

		host_vk.vkGetPhysicalDeviceFormatProperties(host_vk.physical, candidates[index], &properties);
		if ((properties.optimalTilingFeatures & (VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT |
			VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) == (VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT |
			VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT))
			return candidates[index];
	}
	return VK_FORMAT_UNDEFINED;
}

static void cube_destroy(struct cube *cube)
{
	int face;

	for (face = 0; face < 6; face++)
	{
		if (cube->faces[face])
		{
			host_vk_pass_view_forget(cube->faces[face]);
			vkDestroyImageView(B.device, cube->faces[face], NULL);
		}
	}
	if (cube->sampled)
		vkDestroyImageView(B.device, cube->sampled, NULL);
	if (cube->image)
		vkDestroyImage(B.device, cube->image, NULL);
	if (cube->memory)
		vkFreeMemory(B.device, cube->memory, NULL);
	memset(cube, 0, sizeof(*cube));
}

/* a cube no longer used: destroyed once the frames that may still read it have passed */
static void cube_retire(struct cube *cube)
{
	unsigned slot;

	if (!cube->image)
		return;
	host_vk_frame_command();
	slot = (unsigned)B.frame;
	if (graveyard_count[slot] == graveyard_capacity[slot])
	{
		unsigned capacity = graveyard_capacity[slot] ? graveyard_capacity[slot] * 2 : CUBES;
		struct cube *grown = realloc(graveyard[slot], capacity * sizeof(*grown));

		if (!grown)
		{
			/* (kept: a leak rather than an image destroyed under the GPU) */
			memset(cube, 0, sizeof(*cube));
			return;
		}
		graveyard[slot] = grown;
		graveyard_capacity[slot] = capacity;
	}
	graveyard[slot][graveyard_count[slot]++] = *cube;
	memset(cube, 0, sizeof(*cube));
}

void host_vk_shadow_frame_reset(unsigned slot)
{
	unsigned index;

	for (index = 0; index < graveyard_count[slot]; index++)
		cube_destroy(&graveyard[slot][index]);
	graveyard_count[slot] = 0;
}

static int cube_make(struct cube *cube)
{
	VkImageCreateInfo info = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
	VkImageViewCreateInfo view = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
	VkMemoryAllocateInfo allocation = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
	VkMemoryRequirements requirements;
	int face;

	if (cube->image)
		return 1;
	if (cubes_failed)
		return 0;
	if (!cube_format)
		cube_format = format_choose();
	if (!cube_format)
	{
		host_logf(HOST_LOG_WARN, "vk: no depth format can be drawn into and sampled: Modern Dynamic Shadows are not drawn");
		cubes_failed = 1;
		return 0;
	}
	info.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
	info.imageType = VK_IMAGE_TYPE_2D;
	info.format = cube_format;
	info.extent.width = info.extent.height = cube_size;
	info.extent.depth = 1;
	info.mipLevels = 1;
	info.arrayLayers = 6;
	info.samples = VK_SAMPLE_COUNT_1_BIT;
	info.tiling = VK_IMAGE_TILING_OPTIMAL;
	info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	if (!HOST_VK_CHECK(vkCreateImage(B.device, &info, NULL, &cube->image)))
		goto fail;
	vkGetImageMemoryRequirements(B.device, cube->image, &requirements);
	allocation.allocationSize = requirements.size;
	allocation.memoryTypeIndex = host_vk_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	if (allocation.memoryTypeIndex == UINT32_MAX ||
		!HOST_VK_CHECK(vkAllocateMemory(B.device, &allocation, NULL, &cube->memory)) ||
		!HOST_VK_CHECK(vkBindImageMemory(B.device, cube->image, cube->memory, 0)))
		goto fail;
	view.image = cube->image;
	view.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
	view.format = cube_format;
	view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
	view.subresourceRange.levelCount = 1;
	view.subresourceRange.layerCount = 6;
	if (!HOST_VK_CHECK(vkCreateImageView(B.device, &view, NULL, &cube->sampled)))
		goto fail;
	view.viewType = VK_IMAGE_VIEW_TYPE_2D;
	view.subresourceRange.layerCount = 1;
	for (face = 0; face < 6; face++)
	{
		view.subresourceRange.baseArrayLayer = (uint32_t)face;
		if (!HOST_VK_CHECK(vkCreateImageView(B.device, &view, NULL, &cube->faces[face])))
			goto fail;
		host_vk_pass_view_note(cube->faces[face], cube_format, VK_SAMPLE_COUNT_1_BIT);
	}
	cube->layout = VK_IMAGE_LAYOUT_UNDEFINED;
	cube->clear_faces = 0;
	return 1;
fail:
	host_logf(HOST_LOG_WARN, "vk: a %ux%u shadow cube could not be made: Modern Dynamic Shadows are not drawn until the "
		"next map", (unsigned)cube_size, (unsigned)cube_size);
	cube_destroy(cube);
	cubes_failed = 1;
	return 0;
}

static void cube_transition(VkCommandBuffer command, struct cube *cube, VkImageLayout layout)
{
	VkImageMemoryBarrier barrier = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
	VkPipelineStageFlags source_stage, destination_stage;

	host_vk_barrier_scope(cube->layout, layout, &source_stage, &barrier.srcAccessMask, &destination_stage,
		&barrier.dstAccessMask);
	barrier.oldLayout = cube->layout;
	barrier.newLayout = layout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = cube->image;
	barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.layerCount = 6;
	vkCmdPipelineBarrier(command, source_stage, destination_stage, 0, 0, NULL, 0, NULL, 1, &barrier);
	cube->layout = layout;
}

static void cubes_release(void)
{
	int index;

	for (index = 0; index < CUBES; index++)
		cube_retire(&cubes[index]);
	cubes_failed = 0;
}

/* VK_COMMAND_SHADOW_RESET */
void host_vk_shadow_reset_command(void)
{
	cubes_release();
	cube_size = 0;
	/* (receiver_cubes stay: the guest tells them only when they change, and a cube made again answers to its id) */
}

/* VK_COMMAND_SHADOW_RECEIVER */
void host_vk_shadow_receiver_command(const struct vk_command_shadow_receiver *command)
{
	receiver_cubes[0] = command->cubes[0];
	receiver_cubes[1] = command->cubes[1];
}

/* the cube a receiver reads in binding SHADOW0 + index (a cube view drawn this frame or before), or VK_NULL_HANDLE */
VkImageView host_vk_shadow_receiver_view(int index)
{
	uint32_t cube = receiver_cubes[index];

	if (cube < 1 || cube > CUBES || !cubes[cube - 1].image || cubes[cube - 1].layout != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
		return VK_NULL_HANDLE;
	return cubes[cube - 1].sampled;
}

/* ---------- the casters' pipeline */

static VkPipeline caster_pipeline(void)
{
	VkPipelineShaderStageCreateInfo stages[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO },
		{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
	VkVertexInputBindingDescription binding;
	VkVertexInputAttributeDescription attributes[4];
	VkPipelineVertexInputStateCreateInfo vertex_input = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
	VkPipelineInputAssemblyStateCreateInfo assembly = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
	VkPipelineViewportStateCreateInfo viewport = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
	VkPipelineRasterizationStateCreateInfo raster = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
	VkPipelineMultisampleStateCreateInfo multisample = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
	VkPipelineDepthStencilStateCreateInfo depth = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
	VkPipelineColorBlendStateCreateInfo blend = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
	VkDynamicState dynamic_states[3] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS };
	VkPipelineDynamicStateCreateInfo dynamic = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
	VkPipelineRenderingCreateInfo rendering = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
	VkGraphicsPipelineCreateInfo info = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
	VkDescriptorSetLayoutBinding set_binding;
	VkDescriptorSetLayoutCreateInfo set_info = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
	VkPipelineLayoutCreateInfo layout = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
	VkPushConstantRange constants;
	VkDescriptorSetLayout set_layouts[2];

	if (C.pipeline || C.tried)
		return C.pipeline;
	C.tried = 1;
	C.vertex = host_vk_shader_module(modern_shadow_caster_vertex_glsl(), 0, "shadow caster vertex shader");
	C.fragment = host_vk_shader_module(modern_shadow_caster_fragment_glsl(), 1, "shadow caster fragment shader");
	if (!C.vertex || !C.fragment)
		return VK_NULL_HANDLE;
	memset(&set_binding, 0, sizeof(set_binding));
	set_binding.binding = 0;
	set_binding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	set_binding.descriptorCount = 1;
	set_binding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	set_info.bindingCount = 1;
	set_info.pBindings = &set_binding;
	if (!HOST_VK_CHECK(vkCreateDescriptorSetLayout(B.device, &set_info, NULL, &C.bones_layout)))
		return VK_NULL_HANDLE;
	set_binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	set_binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	if (!HOST_VK_CHECK(vkCreateDescriptorSetLayout(B.device, &set_info, NULL, &C.alpha_layout)))
		return VK_NULL_HANDLE;
	set_layouts[0] = C.bones_layout;
	set_layouts[1] = C.alpha_layout;
	constants.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
	constants.offset = 0;
	constants.size = sizeof(struct caster_constants);
	layout.setLayoutCount = 2;
	layout.pSetLayouts = set_layouts;
	layout.pushConstantRangeCount = 1;
	layout.pPushConstantRanges = &constants;
	if (!HOST_VK_CHECK(vkCreatePipelineLayout(B.device, &layout, NULL, &C.layout)))
		return VK_NULL_HANDLE;
	stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	stages[0].module = C.vertex;
	stages[0].pName = "main";
	stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	stages[1].module = C.fragment;
	stages[1].pName = "main";
	binding.binding = 0;
	binding.stride = sizeof(struct modern_shadow_vertex);
	binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
	attributes[0].location = 0;
	attributes[0].binding = 0;
	attributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	attributes[0].offset = offsetof(struct modern_shadow_vertex, position);
	attributes[1].location = 1;
	attributes[1].binding = 0;
	attributes[1].format = VK_FORMAT_R32G32_SFLOAT;
	attributes[1].offset = offsetof(struct modern_shadow_vertex, nodes);
	attributes[2].location = 2;
	attributes[2].binding = 0;
	attributes[2].format = VK_FORMAT_R32_SFLOAT;
	attributes[2].offset = offsetof(struct modern_shadow_vertex, weight);
	attributes[3].location = 3;
	attributes[3].binding = 0;
	attributes[3].format = VK_FORMAT_R32G32_SFLOAT;
	attributes[3].offset = offsetof(struct modern_shadow_vertex, uv);
	vertex_input.vertexBindingDescriptionCount = 1;
	vertex_input.pVertexBindingDescriptions = &binding;
	vertex_input.vertexAttributeDescriptionCount = 4;
	vertex_input.pVertexAttributeDescriptions = attributes;
	assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	viewport.viewportCount = 1;
	viewport.scissorCount = 1;
	raster.polygonMode = VK_POLYGON_MODE_FILL;
	raster.cullMode = VK_CULL_MODE_NONE;
	raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	/* (a settled grenade's slope bias: dynamic, 0 for every other light) */
	raster.depthBiasEnable = VK_TRUE;
	raster.lineWidth = 1.0f;
	multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	/* Reversed floating-point depth keeps distant precision: cleared to 0, nearer is greater */
	depth.depthTestEnable = VK_TRUE;
	depth.depthWriteEnable = VK_TRUE;
	depth.depthCompareOp = VK_COMPARE_OP_GREATER;
	depth.maxDepthBounds = 1.0f;
	blend.attachmentCount = 0;
	dynamic.dynamicStateCount = 3;
	dynamic.pDynamicStates = dynamic_states;
	rendering.depthAttachmentFormat = cube_format;
	info.pNext = &rendering;
	info.stageCount = 2;
	info.pStages = stages;
	info.pVertexInputState = &vertex_input;
	info.pInputAssemblyState = &assembly;
	info.pViewportState = &viewport;
	info.pRasterizationState = &raster;
	info.pMultisampleState = &multisample;
	info.pDepthStencilState = &depth;
	info.pColorBlendState = &blend;
	info.pDynamicState = &dynamic;
	info.layout = C.layout;
	info.basePipelineIndex = -1;
	/* (a driver without dynamic rendering: a render pass of the renderings' formats and samples, host_vk_passes.c) */
	info.renderPass = host_vk_pass_for_pipeline(&rendering, multisample.rasterizationSamples, 0);
	if (info.renderPass)
		info.pNext = rendering.pNext;
	if (!HOST_VK_CHECK(vkCreateGraphicsPipelines(B.device, B.pipeline_cache, 1, &info, NULL, &C.pipeline)))
		C.pipeline = VK_NULL_HANDLE;
	return C.pipeline;
}

/* ---------- drawing a light's cubes */

/* the set of a cutout's texture (a 2D image of the guest's), or the 2D dummy's for none */
static VkDescriptorSet alpha_set(struct host_vk_frame *frame, uint32_t id)
{
	const struct host_vk_image *image = id ? host_vk_image_get(id) : NULL;
	VkDescriptorImageInfo info;
	VkWriteDescriptorSet write = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
	struct vk_sampler_state state;
	VkDescriptorSet set;

	memset(&state, 0, sizeof(state));
	state.min_filter = state.mag_filter = 1;
	/* (repeat: VK_SAMPLER_ADDRESS_MODE_REPEAT is 0) */
	info.sampler = host_vk_sampler_get(&state);
	info.imageView = image && image->kind == VK_IMAGE_2D ? image->view : host_vk_dummy_view(0);
	info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	if (!info.sampler || !info.imageView)
		return VK_NULL_HANDLE;
	set = host_vk_set_allocate(frame, C.alpha_layout);
	if (!set)
		return VK_NULL_HANDLE;
	write.dstSet = set;
	write.dstBinding = 0;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.pImageInfo = &info;
	vkUpdateDescriptorSets(B.device, 1, &write, 0, NULL);
	return set;
}

/* a face of a cube: cleared where it held something (or was never written), and the draws of the view that touch it
drawn. 0 if a draw's data could not be found. */
static void face_draw(VkCommandBuffer command, struct cube *cube, int face, const struct vk_command_shadow_cube *light,
	uint32_t view, VkDescriptorSet bones, float bias)
{
	VkRenderingAttachmentInfo depth = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
	VkRenderingInfo info = { VK_STRUCTURE_TYPE_RENDERING_INFO };
	struct host_vk_frame *frame = &B.frames[B.frame];
	struct caster_constants constants;
	VkViewport viewport;
	VkRect2D scissor;
	uint32_t index, drawn = 0, last_alpha = UINT32_MAX;
	unsigned bit = 1u << face;
	int any = 0;

	for (index = 0; index < light->count; index++)
	{
		if ((light->draws[index].views & view) && (light->draws[index].faces & bit))
			any = 1;
	}
	/* (an empty face already cleared stays as it is) */
	if (!any && (cube->clear_faces & bit))
		return;
	depth.imageView = cube->faces[face];
	depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depth.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	depth.clearValue.depthStencil.depth = 0.0f;
	info.renderArea.extent.width = info.renderArea.extent.height = cube_size;
	info.layerCount = 1;
	info.pDepthAttachment = &depth;
	host_vk_cmd_begin_rendering(command, &info);
	if (any)
	{
		viewport.x = viewport.y = 0.0f;
		viewport.width = viewport.height = (float)cube_size;
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		scissor.offset.x = scissor.offset.y = 0;
		scissor.extent.width = scissor.extent.height = cube_size;
		vkCmdSetViewport(command, 0, 1, &viewport);
		vkCmdSetScissor(command, 0, 1, &scissor);
		vkCmdSetDepthBias(command, 0.0f, 0.0f, bias);
		vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pipeline);
		vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, C.layout, 0, 1, &bones, 0, NULL);
		memcpy(constants.light, light->light, sizeof(constants.light));
		constants.face = face;
		constants.unused = 0;
		for (index = 0; index < light->count; index++)
		{
			const struct vk_shadow_draw *draw = &light->draws[index];
			VkBuffer buffer;
			VkDeviceSize offset;

			if (!(draw->views & view) || !(draw->faces & bit))
				continue;
			if (!host_vk_data_find(draw->mesh.id, draw->mesh.offset, draw->index_offset + draw->index_count * 2, &buffer,
				&offset))
				continue;
			if (draw->alpha != last_alpha)
			{
				VkDescriptorSet set = alpha_set(frame, draw->alpha);

				if (!set)
					continue;
				vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, C.layout, 1, 1, &set, 0, NULL);
				last_alpha = draw->alpha;
			}
			memcpy(constants.uv_transform, draw->uv_transform, sizeof(constants.uv_transform));
			constants.alpha_test = draw->alpha != 0;
			constants.bone_base = (int32_t)draw->bone_base;
			vkCmdPushConstants(command, C.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
				sizeof(constants), &constants);
			vkCmdBindVertexBuffers(command, 0, 1, &buffer, &offset);
			vkCmdBindIndexBuffer(command, buffer, offset + draw->index_offset, VK_INDEX_TYPE_UINT16);
			vkCmdDrawIndexed(command, draw->index_count, 1, 0, 0, 0);
			drawn++;
		}
	}
	host_vk_cmd_end_rendering(command);
	if (drawn)
		cube->clear_faces &= ~bit;
	else
		cube->clear_faces |= bit;
}

/* VK_COMMAND_SHADOW_CUBE */
void host_vk_shadow_cube_command(const struct vk_command_shadow_cube *light, uint32_t size)
{
	struct host_vk_frame *frame = &B.frames[B.frame];
	VkDescriptorBufferInfo bones_info;
	VkWriteDescriptorSet write = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
	VkDescriptorSet bones;
	VkCommandBuffer command;
	VkBuffer bones_buffer;
	VkDeviceSize bones_offset, bones_size;
	float bias = 0.0f;
	int view, face;

	if (size < sizeof(*light) || light->count > (size - sizeof(*light)) / sizeof(light->draws[0]) ||
		light->slot >= VK_SHADOW_SLOTS || light->size < 16 || light->size > 8192)
		return;
	if (light->size != cube_size)
	{
		cubes_release();
		cube_size = light->size;
	}
	if (!cube_make(&cubes[light->slot * 2]) || (light->view_map && !cube_make(&cubes[light->slot * 2 + 1])))
		return;
	if (!cube_format || !caster_pipeline() || !host_vk_dummies_ready())
		return;
	bones_size = (VkDeviceSize)(light->bone_count ? light->bone_count : 1) * 16 * sizeof(float);
	if (!host_vk_data_find(light->bones.id, light->bones.offset, (uint32_t)bones_size, &bones_buffer, &bones_offset))
		return;
	bones = host_vk_set_allocate(frame, C.bones_layout);
	if (!bones)
		return;
	bones_info.buffer = bones_buffer;
	bones_info.offset = bones_offset;
	bones_info.range = bones_size;
	write.dstSet = bones;
	write.dstBinding = 0;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	write.pBufferInfo = &bones_info;
	vkUpdateDescriptorSets(B.device, 1, &write, 0, NULL);
	/* Half a raster subpixel of slope compensates for steep depth gradients under a settled grenade. Negative moves
	casters away in reversed Z (modern_shadows_gl.c's ground_slope) */
	if (light->ground_bias != 0.0f)
	{
		uint32_t bits = host_vk.properties.limits.subPixelPrecisionBits;

		bias = bits > 0 && bits < 21 ? -0.5f / (float)(1u << bits) : 0.0f;
	}
	/* (the cutouts' textures made readable, and the game's rendering ended: the faces are renderings of their own) */
	host_vk_textures_flush();
	host_vk_rendering_end();
	command = host_vk_frame_command();
	for (view = 0; view < (light->view_map ? 2 : 1); view++)
	{
		struct cube *cube = &cubes[light->slot * 2 + view];

		/* (a cube never drawn holds nothing known) */
		if (cube->layout == VK_IMAGE_LAYOUT_UNDEFINED)
			cube->clear_faces = 0;
		cube_transition(command, cube, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
		for (face = 0; face < 6; face++)
			face_draw(command, cube, face, light, view ? MODERN_SHADOW_VIEW : MODERN_SHADOW_WORLD, bones, bias);
		cube_transition(command, cube, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	}
}
