/*
CUSTOM_EDITION_GEOMETRY.C

The model and structure BSP geometry of Halo Custom Edition maps, made into
the geometry this build draws (custom_edition_cache.h).

Custom Edition keeps geometry as Halo PC draws it. A model's parts hold no
vertices: their strips and uncompressed vertices lie in the map's model data,
which no tag holds, and when a model's parts have local nodes, each vertex
names its nodes through a table of its part's. A structure BSP's materials
hold uncompressed environment and lightmap vertices. This build draws
compressed vertices only, from Direct3D buffers that Xbox caches carry ready
made, so every part and material has its vertices compressed by the game's
own rasterizer_geometry_compress_vertices and its buffers made by the game's
own rasterizer_vertex_buffer_new and rasterizer_triangle_buffer_new. The
strips need no change. Against the Xbox maps of build 2276, whose models have
this build's layout, the models the two versions of Blood Gulch share have
the same strips and positions, and their compressed texture coordinates,
node indices and node weights are what the compressor makes of the Custom
Edition vertices (docs/custom_edition_caches.md).
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries/cseries_windows.h"
#include "errors.h"
#include "tag_files/tag_groups.h"
#include "models/model_definitions.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_geometry.h"
#include "rasterizer/rasterizer_model_types.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structures.h"
#include "cache_file_formats.h"
#include "custom_edition_cache.h"
#include "custom_edition_errors.h"
#include "model_strip.h"
#include "model_geometry_types.h"
#include "mods.h"
#include "map_loading.h"

#include <math.h>
#include <stdlib.h>
#include <xtl.h>

/* (rasterizer_xbox_hardware_geometry.c) */
boolean rasterizer_vertex_buffer_new(struct vertex_buffer *vertex_buffer, long vertex_type, long count,
	void const *vertices, long buffer_size);
void rasterizer_vertex_buffer_delete(struct vertex_buffer *vertex_buffer);
boolean rasterizer_triangle_buffer_new(struct triangle_buffer *triangle_buffer, short triangle_type, long count,
	void const *triangles);
void rasterizer_triangle_buffer_delete(struct triangle_buffer *triangle_buffer);

/* ---------- constants */

enum
{
	GBXMODEL_GROUP_TAG = 'mod2',
};

enum
{
	/* a gbxmodel's parts have node tables of their own (OpenSauce
	model_definitions.hpp, gbxmodel_definition::parts_have_local_nodes) */
	_gbxmodel_parts_have_local_nodes_bit = 1,
};

/* rasterizer_geometry_compress_vertices clamps normals and the like to
[-1, 1] and asserts the packed vector is within 0.01 of the original: a
component this far past 1 stays within that after the packing's rounding
(every vector of the maps examined is within 1.0001) */
#define MAXIMUM_COMPRESSIBLE_COMPONENT 1.005f

/* the most room a map's models, or a structure BSP, are given for their
compressed vertices and strip indices: several times what the largest maps
take (some 470000 model vertices, 15 MB), and far less than the 4 GB past
which the sizes would wrap. Parts and materials may name the same vertices,
each checked alone (cache_file_formats.c), so the file's size does not bound
what they add up to */
#define MAXIMUM_GEOMETRY_BYTES 0x8000000

/* ---------- structures */

/* The environment vertex of rasterizer_geometry.c is also the beginning
of an uncompressed model vertex, up to its skinning data. */
struct environment_vertex_uncompressed
{
	real_point3d position;
	real_vector3d normal;
	real_vector3d binormal;
	real_vector3d tangent;
	real_point2d texcoord;
};

typedef char verify_environment_vertex_size[
	sizeof(struct environment_vertex_uncompressed) == offsetof(struct model_vertex_uncompressed, nodes) ? 1 : -1];

/* A model part as Custom Edition caches hold it (OpenSauce
model_definitions.hpp, gbxmodel_geometry_part). Where this build keeps its
buffers it keeps the kind, length and place of its strip and vertices in the
model data (cache_file_formats.c checked they lie within it), and after them
the table its vertices' node indices go through when the model's parts have
local nodes. */
struct custom_edition_model_part
{
	unsigned long flags;
	short shader_index;
	char previous_part_index;
	char next_part_index;
	short centroid_primary_node_index;
	short centroid_secondary_node_index;
	real centroid_primary_node_weight;
	real centroid_secondary_node_weight;
	real_point3d centroid;
	struct tag_block uncompressed_vertices;
	struct tag_block compressed_vertices;
	struct tag_block triangles;
	short strip_type;
	word pad1;
	long strip_triangle_count;
	unsigned long strip_offset;
	unsigned long unused1;
	short vertex_type;
	word pad2;
	long vertex_count;
	unsigned long unused2[2];
	unsigned long vertex_offset;
	byte pad3[3];
	byte local_node_count;
	byte local_node_indices[MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART];
	word pad4;
};

typedef char verify_custom_edition_model_part_size[
	sizeof(struct custom_edition_model_part) == 0x84 ? 1 : -1];
typedef char verify_custom_edition_model_part_vertex_offset[
	offsetof(struct custom_edition_model_part, vertex_offset) == 0x64 ? 1 : -1];
typedef char verify_structure_material_size[
	sizeof(struct structure_material) == 0x100 ? 1 : -1];

/* A part of a model with more nodes than the renderer skins at once
(RASTERIZER_MAXIMUM_NODES_PER_MODEL - 1): its vertices name the part's own
nodes, and before it is drawn the renderer is given those nodes' matrices
alone (rasterizer_model_part_skinning, by its vertex buffer). Custom Edition
models of so many nodes have local nodes, at most
MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART to a part. */
struct part_palette
{
	struct vertex_buffer const *vertex_buffer;
	byte node_count;
	byte nodes[MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART];
};

/* what the models of a map need, counted before any is converted */
struct model_geometry_totals
{
	long part_count;
	long vertex_count;
	long strip_index_count;
	long largest_part_vertex_count;
	/* the parts of models of more nodes than the renderer skins at once */
	long many_node_part_count;
	/* the room the parts' compressed vertices and strips take */
	unsigned long geometry_bytes;
};

/* the model parts given buffers, and the parts of models of many nodes, in
the order they were converted */
struct converted_models
{
	struct model_geometry_part **parts;
	long part_count;
	struct part_palette *palettes;
	long palette_count;
};

/* the compressed vertices and strips of a tag bundle's model */
struct injected_geometry
{
	byte *geometry;
	boolean contiguous;
};

struct custom_edition_geometry_globals
{
	/* the map's models: their parts that have buffers, and the compressed
	vertices and strips their buffers were made from */
	struct converted_models models;
	byte *model_geometry;
	boolean model_geometry_contiguous;

	/* the models of tag bundles added to a map (tag_injector.c), each
	converted alone: their parts (as many as there is room for), and each
	one's geometry */
	struct converted_models injected;
	long injected_part_capacity;
	long injected_palette_capacity;
	struct injected_geometry *injected_geometries;
	long injected_geometry_count;
	long injected_geometry_capacity;

	/* the structure BSP whose materials have buffers, and the compressed
	vertices those were made from */
	struct structure_bsp *structure_bsp;
	byte *structure_bsp_vertices;
	boolean structure_bsp_vertices_contiguous;
};

/* ---------- globals */

static struct custom_edition_geometry_globals custom_edition_geometry_globals;

/* ---------- private code */

static boolean vector_compressible(
	real_vector3d const *vector)
{
	/* a NaN fails every comparison */
	return fabs(vector->i) <= MAXIMUM_COMPRESSIBLE_COMPONENT &&
		fabs(vector->j) <= MAXIMUM_COMPRESSIBLE_COMPONENT &&
		fabs(vector->k) <= MAXIMUM_COMPRESSIBLE_COMPONENT;
}

static boolean tangent_frame_valid(
	struct environment_vertex_uncompressed const *vertex)
{
	return vector_compressible(&vertex->binormal) && vector_compressible(&vertex->tangent);
}

/* NONE for geometry that cannot supply its own tangent frames. */
static long invalid_tangent_count(
	byte const *vertices,
	long count,
	long stride)
{
	long index;
	long invalid = 0;

	for (index = 0; index < count; index++)
	{
		struct environment_vertex_uncompressed const *vertex = (void const *)(vertices + index * stride);

		if (!__builtin_isfinite(vertex->position.x) || !__builtin_isfinite(vertex->position.y) ||
			!__builtin_isfinite(vertex->position.z) || !vector_compressible(&vertex->normal) ||
			!__builtin_isfinite(vertex->texcoord.x) || !__builtin_isfinite(vertex->texcoord.y))
		{
			error(_error_silent, "custom edition: vertex %ld has invalid position, normal or texture coordinates",
				index);
			return NONE;
		}
		if (!tangent_frame_valid(vertex))
		{
			if (dot_product3d(&vertex->normal, &vertex->normal) <= 0.000001f)
			{
				error(_error_silent, "custom edition: vertex %ld's normal is too short to reconstruct its tangents",
					index);
				return NONE;
			}
			invalid++;
		}
	}
	return invalid;
}

/* Orthogonalize the triangle's texture derivatives against the smooth
vertex normal. Mirrored texture coordinates reverse the binormal. */
static boolean tangent_frame_make(
	struct environment_vertex_uncompressed *vertex,
	real_vector3d const *du,
	real_vector3d const *dv)
{
	real_vector3d normal = vertex->normal;
	real_vector3d tangent;
	real length;

	scale_vector3d(&normal, 1.f / sqrtf(dot_product3d(&normal, &normal)), &normal);
	if (du)
	{
		scale_vector3d(&normal, dot_product3d(&normal, du), &tangent);
		subtract_vectors3d(du, &tangent, &tangent);
	}
	else
		perpendicular3d(&normal, &tangent);
	length = dot_product3d(&tangent, &tangent);
	if (!__builtin_isfinite(length) || length <= 0.000001f)
		return FALSE;
	scale_vector3d(&tangent, 1.f / sqrtf(length), &vertex->tangent);
	cross_product3d(&normal, &vertex->tangent, &vertex->binormal);
	if (dv && dot_product3d(&vertex->binormal, dv) < 0.f)
		scale_vector3d(&vertex->binormal, -1.f, &vertex->binormal);
	return tangent_frame_valid(vertex);
}

/* One pass over the strip or material, taking the first usable triangle
for each bad frame. Collapsed UVs and unused vertices have no texture
direction, so use a perpendicular to the normal. Only scratch is changed. */
static boolean reconstruct_tangents(
	byte *vertices,
	long count,
	long stride,
	word const *strip,
	struct structure_surface const *surfaces,
	long triangles)
{
	long index;

	for (index = 0; index < triangles; index++)
	{
		word const *indices = strip ? strip + index : surfaces[index].vertex_indices;
		struct environment_vertex_uncompressed *v[NUMBER_OF_VERTICES_PER_TRIANGLE];
		real_vector3d a, b, du, dv;
		real u1, u2, v1, v2, determinant;
		short corner;

		for (corner = 0; corner < NUMBEROF(v); corner++)
		{
			if (indices[corner] >= count)
			{
				error(_error_silent, "custom edition: triangle %ld names vertex %u of %ld",
					index, indices[corner], count);
				return FALSE;
			}
			v[corner] = (void *)(vertices + indices[corner] * stride);
		}
		if (tangent_frame_valid(v[0]) && tangent_frame_valid(v[1]) && tangent_frame_valid(v[2]))
			continue;
		u1 = v[1]->texcoord.x - v[0]->texcoord.x;
		u2 = v[2]->texcoord.x - v[0]->texcoord.x;
		v1 = v[1]->texcoord.y - v[0]->texcoord.y;
		v2 = v[2]->texcoord.y - v[0]->texcoord.y;
		determinant = u1*v2 - u2*v1;
		if (!__builtin_isfinite(determinant) || fabs(determinant) < 0.000001f)
			continue;
		vector_from_points3d(&v[0]->position, &v[1]->position, &a);
		vector_from_points3d(&v[0]->position, &v[2]->position, &b);
		du.i = (a.i*v2 - b.i*v1) / determinant;
		du.j = (a.j*v2 - b.j*v1) / determinant;
		du.k = (a.k*v2 - b.k*v1) / determinant;
		dv.i = (b.i*u1 - a.i*u2) / determinant;
		dv.j = (b.j*u1 - a.j*u2) / determinant;
		dv.k = (b.k*u1 - a.k*u2) / determinant;
		for (corner = 0; corner < NUMBEROF(v); corner++)
			if (!tangent_frame_valid(v[corner]))
				tangent_frame_make(v[corner], &du, &dv);
	}
	for (index = 0; index < count; index++)
	{
		struct environment_vertex_uncompressed *vertex = (void *)(vertices + index * stride);

		if (!tangent_frame_valid(vertex) && !tangent_frame_make(vertex, NULL, NULL))
			return FALSE;
	}
	return TRUE;
}

/* The byte range was checked at load. Only a separate, wholly missing
   strip may be dropped. Leave its bytes alone, as other parts can share them. */
static long custom_edition_strip_triangle_count(
	struct custom_edition_model_part const *part,
	word const *strip)
{
	long length = part->strip_triangle_count + 2;
	long i;

	for (i = 0; i < length; i++)
	{
		if (strip[i] >= part->vertex_count)
		{
			if (model_strip_missing_vertices(strip, length, i, part->vertex_count))
				return i - 3;
			error(_error_silent, "custom edition: strip index %ld is %u, outside %ld vertices",
				i, (unsigned)strip[i], part->vertex_count);
			return NONE;
		}
	}
	return part->strip_triangle_count;
}

/* Whether this build can draw the part `part` of `model` (`part_count`
parts in its geometry) from `vertices`: each node, shader and part index
names what exists. Tangents are checked on conversion.
Node indices are checked as the model data holds them, local to the part
when the model's parts have local nodes. */
static boolean custom_edition_model_part_verify(
	struct model const *model,
	struct custom_edition_model_part const *part,
	long part_count,
	struct model_vertex_uncompressed const *vertices)
{
	boolean local_nodes = TEST_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit);
	long node_limit = local_nodes ? part->local_node_count : model->nodes.count;
	long vertex_index;
	long node_index;

	if (part->shader_index < 0 || part->shader_index >= model->shaders.count ||
		part->centroid_primary_node_index < 0 || part->centroid_primary_node_index >= model->nodes.count ||
		part->centroid_secondary_node_index < 0 || part->centroid_secondary_node_index >= model->nodes.count ||
		part->previous_part_index < NONE || part->previous_part_index >= part_count ||
		part->next_part_index < NONE || part->next_part_index >= part_count ||
		(local_nodes && (part->local_node_count == 0 || part->local_node_count > MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART)))
	{
		return FALSE;
	}
	if (local_nodes)
	{
		for (node_index = 0; node_index < part->local_node_count; node_index++)
		{
			if (part->local_node_indices[node_index] >= model->nodes.count)
			{
				return FALSE;
			}
		}
	}
	for (vertex_index = 0; vertex_index < part->vertex_count; vertex_index++)
	{
		struct model_vertex_uncompressed const *vertex = &vertices[vertex_index];

		if (vertex->nodes[0] < 0 || vertex->nodes[0] >= node_limit ||
			vertex->nodes[1] < 0 || vertex->nodes[1] >= node_limit ||
			!__builtin_isfinite(vertex->node_weights[0]) ||
			!__builtin_isfinite(vertex->node_weights[1]))
		{
			return FALSE;
		}
	}

	return TRUE;
}

/* Halo PC draws a part's strip as it is, so a strip index past the part's
vertices draws whatever vertices follow them there: a stray triangle. Some
maps' tools left such indices (HaloMD's acrophobia_1: its flamethrower). Each
is given the index before it in the strip (the first, the strip's first
index in range), so the triangles it was in are drawn as none, and the part
passes custom_edition_model_part_verify instead of the map being refused.
The number of indices given another. */
static long model_strips_repair(
	struct model const *model,
	struct custom_edition_load_report const *report,
	byte *model_data)
{
	long repaired = 0;
	long geometry_index;

	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part const *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);
			word *strip = (word *)(model_data + report->model_index_data_offset + part->strip_offset);
			long count = part->strip_triangle_count + 2;
			long fill = NONE;
			long index;

			if (part->vertex_count <= 0 || part->strip_triangle_count < 0)
				continue;
			for (index = 0; index < count && fill == NONE; index++)
			{
				if (strip[index] < part->vertex_count)
					fill = strip[index];
			}
			if (fill == NONE)
				continue;
			for (index = 0; index < count; index++)
			{
				if (strip[index] >= part->vertex_count)
				{
					strip[index] = (word)fill;
					repaired++;
				}
				fill = strip[index];
			}
		}
	}

	return repaired;
}

/* whether the model has more nodes than the renderer skins at once, and so
is drawn a part's own nodes at a time */
static boolean model_has_many_nodes(
	struct model const *model)
{
	return model->nodes.count >= RASTERIZER_MAXIMUM_NODES_PER_MODEL;
}

/* The nodes the part's vertices name, at most
MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART of them, into `nodes`: their count, or
NONE when there are more, or a vertex names a node the model lacks. */
static long part_nodes_used(
	struct model const *model,
	struct custom_edition_model_part const *part,
	struct model_vertex_uncompressed const *vertices,
	byte nodes[MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART])
{
	long count = 0;
	long vertex_index;

	for (vertex_index = 0; vertex_index < part->vertex_count; vertex_index++)
	{
		long slot;

		for (slot = 0; slot < 2; slot++)
		{
			short node = vertices[vertex_index].nodes[slot];
			long index;

			if (node < 0 || node >= model->nodes.count)
				return NONE;
			for (index = 0; index < count && nodes[index] != node; index++)
				;
			if (index == count)
			{
				if (count == MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART)
					return NONE;
				nodes[count++] = (byte)node;
			}
		}
	}

	return count;
}

/* Halo PC skins a model's nodes all at once; this build's renderer at most
RASTERIZER_MAXIMUM_NODES_PER_MODEL - 1, so a model of more is drawn a part's
own nodes at a time (local nodes). A model of more whose parts have none is
given them here: each part the nodes its vertices name, its vertices naming
them by their place there. FALSE, with nothing changed, when a part's
vertices name more than one part holds. */
static boolean model_local_nodes_make(
	struct model *model,
	byte *model_data)
{
	long pass;

	/* (every part checked before any is changed) */
	for (pass = 0; pass < 2; pass++)
	{
		long geometry_index;

		for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
		{
			struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
				&model->geometries,
				geometry_index,
				struct model_geometry);
			long part_index;

			for (part_index = 0; part_index < geometry->parts.count; part_index++)
			{
				struct custom_edition_model_part *part = TAG_BLOCK_GET_ELEMENT(
					&geometry->parts,
					part_index,
					struct custom_edition_model_part);
				struct model_vertex_uncompressed *vertices =
					(struct model_vertex_uncompressed *)(model_data + part->vertex_offset);
				byte nodes[MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART];
				long count = part_nodes_used(model, part, vertices, nodes);
				long vertex_index;

				if (count == NONE)
					return FALSE;
				if (pass == 0)
					continue;
				for (vertex_index = 0; vertex_index < part->vertex_count; vertex_index++)
				{
					long slot;

					for (slot = 0; slot < 2; slot++)
					{
						short local = 0;

						while (nodes[local] != vertices[vertex_index].nodes[slot])
							local++;
						vertices[vertex_index].nodes[slot] = local;
					}
				}
				part->local_node_count = (byte)count;
				csmemcpy(part->local_node_indices, nodes, (size_t)count);
			}
		}
	}
	SET_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit, TRUE);

	return TRUE;
}

/* Gives each part of `model` that names a shader past the model's shaders
the model's last one, rather than the map refused: bigass_v3's oak tree has
geometries left from a third shader the tag no longer has, which no region
permutation draws, beside the same ones drawn with its leaves (its last
shader). Halo PC reads such a part's shader from past the model's
shaders. A model with no shaders is refused. */
static boolean custom_edition_model_prepare(
	struct model *model,
	char const *name,
	struct custom_edition_load_report const *report)
{
	long bound = 0;
	long geometry_index;

	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);

			if (!model->shaders.count)
			{
				error(_error_silent, "custom edition: model '%s', geometry %ld, part %ld needs a shader but the model has none",
					name, geometry_index, part_index);
				return custom_edition_load_refuse("A model is missing its materials. Check for an updated map.");
			}
			/* (a protected model may have been identified only after the
			file walk. Even making local nodes reads its vertices.) */
			if (!custom_edition_model_part_valid((byte const *)part, report))
			{
				error(_error_silent, "custom edition: model '%s', geometry %ld, part %ld has invalid model data",
					name, geometry_index, part_index);
				return FALSE;
			}
			if (part->shader_index < 0 || part->shader_index >= model->shaders.count)
			{
				part->shader_index = (short)(model->shaders.count - 1);
				bound++;
			}
		}
	}
	if (bound)
	{
		error(_error_silent, "custom edition: %ld parts of the model '%s' name shaders it has not got, and are given its last",
			bound, name);
	}

	return TRUE;
}

/* the Tag Injector's model (custom_edition_model_inject): its parts' shaders
bound as custom_edition_model_prepare's are, without a map's model data to
check its parts against */
static void custom_edition_model_part_shaders_bound(
	struct model *model,
	char const *name)
{
	long bound = 0;
	long geometry_index;

	if (model->shaders.count < 1)
		return;
	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);

			if (part->shader_index < 0 || part->shader_index >= model->shaders.count)
			{
				part->shader_index = (short)(model->shaders.count - 1);
				bound++;
			}
		}
	}
	if (bound)
	{
		error(_error_silent, "custom edition: %ld parts of the model '%s' name shaders it has not got, and are given its last",
			bound, name);
	}
}

/* a vector this build cannot compress made one it can: its direction, or
(i, j, k) where it has none (zero, infinite or not a number) */
static boolean vector_repair(
	real_vector3d *vector,
	real i,
	real j,
	real k)
{
	double length;

	if (vector_compressible(vector))
		return FALSE;
	length = sqrt((double)vector->i * vector->i + (double)vector->j * vector->j + (double)vector->k * vector->k);
	if (length > 0.0 && length < HUGE_VAL)
	{
		vector->i = (real)(vector->i / length);
		vector->j = (real)(vector->j / length);
		vector->k = (real)(vector->k / length);
	}
	if (!vector_compressible(vector))
	{
		vector->i = i;
		vector->j = j;
		vector->k = k;
	}

	return TRUE;
}

/* Gives every index of the parts of `model` that names what the model or
part has not got (a node, a part, a vertex) one that it has, and every
vector this build cannot compress its direction, rather than the map
refused: Halo PC draws such parts as they are (Stargate_Infinity's
protected 'tag_2625'). Run before local nodes are made (which need every
vertex's nodes to exist) and before any model is verified: vertices and
strips that parts of different models share are each only given what is
valid in the part of fewer (any part's check passes with it, verified
before or after). A part of no vertices whose strip names some is left to
be refused. */
static void custom_edition_model_parts_repair(
	struct model *model,
	char const *name,
	byte *model_data,
	unsigned long index_data_offset)
{
	boolean local_nodes = TEST_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit);
	long links = 0;
	long nodes = 0;
	long strip_indices = 0;
	long vectors = 0;
	long geometry_index;

	if (model->nodes.count < 1)
		return;
	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);
			struct model_vertex_uncompressed *vertices =
				(struct model_vertex_uncompressed *)(model_data + part->vertex_offset);
			word *strip = (word *)(model_data + index_data_offset + part->strip_offset);
			long node_limit;
			long index;

			if (part->centroid_primary_node_index < 0 || part->centroid_primary_node_index >= model->nodes.count)
			{
				part->centroid_primary_node_index = 0;
				links++;
			}
			if (part->centroid_secondary_node_index < 0 || part->centroid_secondary_node_index >= model->nodes.count)
			{
				part->centroid_secondary_node_index = 0;
				links++;
			}
			if (part->previous_part_index < NONE || part->previous_part_index >= geometry->parts.count)
			{
				part->previous_part_index = NONE;
				links++;
			}
			if (part->next_part_index < NONE || part->next_part_index >= geometry->parts.count)
			{
				part->next_part_index = NONE;
				links++;
			}
			if (local_nodes)
			{
				if (part->local_node_count == 0 || part->local_node_count > MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART)
				{
					if (part->local_node_count == 0)
						part->local_node_indices[0] = 0;
					part->local_node_count = part->local_node_count ? MAXIMUM_NODES_PER_MODEL_GEOMETRY_PART : 1;
					nodes++;
				}
				for (index = 0; index < part->local_node_count; index++)
				{
					if (part->local_node_indices[index] >= model->nodes.count)
					{
						part->local_node_indices[index] = 0;
						nodes++;
					}
				}
			}
			node_limit = local_nodes ? part->local_node_count : model->nodes.count;
			if (part->vertex_count > 0)
			{
				for (index = 0; index < part->strip_triangle_count + 2; index++)
				{
					if (strip[index] >= part->vertex_count)
					{
						/* (the index before it: a triangle of no area) */
						strip[index] = index > 0 ? strip[index - 1] : 0;
						strip_indices++;
					}
				}
			}
			for (index = 0; index < part->vertex_count; index++)
			{
				struct model_vertex_uncompressed *vertex = &vertices[index];
				long slot;

				for (slot = 0; slot < 2; slot++)
				{
					short other = vertex->nodes[1 - slot];

					if (vertex->nodes[slot] < 0 || vertex->nodes[slot] >= node_limit)
					{
						vertex->nodes[slot] = other >= 0 && other < node_limit ? other : 0;
						nodes++;
					}
				}
				vectors += vector_repair(&vertex->normal, 0.0f, 0.0f, 1.0f);
				vectors += vector_repair(&vertex->binormal, 0.0f, 1.0f, 0.0f);
				vectors += vector_repair(&vertex->tangent, 1.0f, 0.0f, 0.0f);
			}
		}
	}
	if (links || nodes || strip_indices || vectors)
	{
		error(_error_silent,
			"custom edition: the model '%s' had %ld part links or centroid nodes, %ld vertex or local nodes and %ld strip indices past what it has, and %ld vectors this build cannot compress: given ones it can draw",
			name, links, nodes, strip_indices, vectors);
	}

	return;
}

/* Adds to `bytes` the room for `vertex_count` vertices of `vertex_size`
bytes and `index_count` strip indices, unless the total would pass
MAXIMUM_GEOMETRY_BYTES. */
static boolean geometry_bytes_add(
	unsigned long *bytes,
	unsigned long vertex_count,
	unsigned long vertex_size,
	unsigned long index_count)
{
	unsigned long added;

	if (vertex_count > MAXIMUM_GEOMETRY_BYTES / vertex_size ||
		index_count > MAXIMUM_GEOMETRY_BYTES / sizeof(word))
	{
		return FALSE;
	}
	added = vertex_count * vertex_size + index_count * sizeof(word);
	if (added > MAXIMUM_GEOMETRY_BYTES - *bytes)
	{
		return FALSE;
	}
	*bytes += added;

	return TRUE;
}

/* Whether this build can draw `model`: every part must pass
custom_edition_model_part_verify, and a model of more nodes than the
renderer skins at once must have local nodes (each part few enough). Adds
what its parts need to `totals`. */
static boolean custom_edition_model_verify(
	struct model const *model,
	char const *name,
	struct custom_edition_load_report const *report,
	byte const *model_data,
	struct model_geometry_totals *totals)
{
	long geometry_index;

	if (model->nodes.count < 1 || model->nodes.count > MAXIMUM_NODES_PER_MODEL ||
		(model_has_many_nodes(model) && !TEST_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit)))
	{
		error(
			_error_silent,
			"custom edition: the model '%s' has %ld nodes; this build draws models of 1 to %d, or up to %d whose parts have local nodes",
			name,
			model->nodes.count,
			RASTERIZER_MAXIMUM_NODES_PER_MODEL - 1,
			MAXIMUM_NODES_PER_MODEL);
		return FALSE;
	}
	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			long triangles;
			struct custom_edition_model_part *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);

			triangles = custom_edition_strip_triangle_count(part,
				(word const *)(model_data + report->model_index_data_offset + part->strip_offset));
			if (triangles == NONE || !custom_edition_model_part_verify(
				model,
				part,
				geometry->parts.count,
				(struct model_vertex_uncompressed const *)(model_data + part->vertex_offset)))
			{
				error(
					_error_silent,
					"custom edition: part %ld of geometry %ld of the model '%s' names a node, vertex, shader or part that does not exist, or has non-finite node weights",
					part_index,
					geometry_index,
					name);
				return FALSE;
			}
			if (triangles != part->strip_triangle_count)
			{
				error(_error_silent, "custom edition: model '%s', geometry %ld, part %ld kept %ld triangles before missing vertices",
					name, geometry_index, part_index, triangles);
				part->strip_triangle_count = triangles;
			}
			if (!geometry_bytes_add(
				&totals->geometry_bytes,
				(unsigned long)part->vertex_count,
				(unsigned long)rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_model_compressed),
				(unsigned long)part->strip_triangle_count + 2))
			{
				error(
					_error_silent,
					"custom edition: the models' parts, to part %ld of geometry %ld of the model '%s', take more than 0x%X bytes of geometry",
					part_index,
					geometry_index,
					name,
					MAXIMUM_GEOMETRY_BYTES);
				return custom_edition_load_refuse("The models exceed the geometry size limit. See debug.txt for details.");
			}
			totals->part_count++;
			if (model_has_many_nodes(model))
				totals->many_node_part_count++;
			totals->vertex_count += part->vertex_count;
			totals->strip_index_count += part->strip_triangle_count + 2;
			totals->largest_part_vertex_count = MAX(totals->largest_part_vertex_count, part->vertex_count);
		}
	}

	return TRUE;
}

/* The model's node for a node the part `part` names by its index among its
local nodes; an index past them is left as it is. */
static short part_model_node(
	struct custom_edition_model_part const *part,
	short node_index)
{
	if (node_index >= 0 && node_index < part->local_node_count)
	{
		return part->local_node_indices[node_index];
	}

	return node_index;
}

/* Makes `part` this build's part for the Custom Edition part `source`,
compressing its vertices (by way of `scratch`, room for all of them) to
`vertices` and copying its strip to `strip`, and gives it buffers. Its
vertices name the model's nodes when local_nodes, else as they are. */
static boolean custom_edition_model_part_convert(
	struct model_geometry_part *part,
	struct custom_edition_model_part const *source,
	boolean local_nodes,
	struct model_vertex_uncompressed const *source_vertices,
	word const *source_strip,
	struct model_vertex_uncompressed *scratch,
	struct model_vertex_compressed *vertices,
	word *strip)
{
	long vertex_size = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_model_compressed);
	long uncompressed_vertex_size = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_model_uncompressed);
	long strip_index_count = source->strip_triangle_count + 2;
	long invalid;

	/* A failure here must never release the map's raw offsets as buffers. */
	csmemset(&part->triangle_buffer, 0, sizeof(part->triangle_buffer));
	csmemset(&part->vertex_buffer, 0, sizeof(part->vertex_buffer));
	csmemcpy(scratch, source_vertices, source->vertex_count * uncompressed_vertex_size);
	invalid = invalid_tangent_count((byte const *)scratch, source->vertex_count, uncompressed_vertex_size);
	if (invalid)
	{
		if (invalid == NONE || !reconstruct_tangents((byte *)scratch, source->vertex_count,
				uncompressed_vertex_size, source_strip, NULL, source->strip_triangle_count))
			return custom_edition_load_refuse("A model could not be rebuilt. Check for an updated map.");
		error(_error_silent, "custom edition: reconstructed %ld model vertex tangent frames", invalid);
	}
	if (local_nodes)
	{
		long vertex_index;

		for (vertex_index = 0; vertex_index < source->vertex_count; vertex_index++)
		{
			short *nodes = scratch[vertex_index].nodes;

			nodes[0] = source->local_node_indices[nodes[0]];
			nodes[1] = source->local_node_indices[nodes[1]];
		}
	}
	rasterizer_geometry_compress_vertices(
		_rasterizer_vertex_type_model_uncompressed,
		source->vertex_count,
		vertices,
		source->vertex_count * vertex_size,
		scratch,
		source->vertex_count * uncompressed_vertex_size);
	csmemcpy(strip, source_strip, strip_index_count * sizeof(*strip));

	part->flags = source->flags & ~FLAG(_model_geometry_part_local_nodes_bit);
	part->shader_index = source->shader_index;
	part->previous_part_index = source->previous_part_index;
	part->next_part_index = source->next_part_index;
	part->centroid_primary_node_index = source->centroid_primary_node_index;
	part->centroid_secondary_node_index = source->centroid_secondary_node_index;
	part->centroid_primary_node_weight = source->centroid_primary_node_weight;
	part->centroid_secondary_node_weight = source->centroid_secondary_node_weight;
	part->centroid = source->centroid;
	/* empty, as in Xbox caches (whatever the map held: the game draws from
	the buffers alone) */
	csmemset(&part->uncompressed_vertices, 0, sizeof(part->uncompressed_vertices));
	csmemset(&part->compressed_vertices, 0, sizeof(part->compressed_vertices));
	csmemset(&part->triangles, 0, sizeof(part->triangles));

	return rasterizer_vertex_buffer_new(
			&part->vertex_buffer,
			_rasterizer_vertex_type_model_compressed,
			source->vertex_count,
			vertices,
			source->vertex_count * vertex_size) &&
		rasterizer_triangle_buffer_new(
			&part->triangle_buffer,
			_triangle_buffer_type_precompiled_strip,
			source->strip_triangle_count,
			strip);
}

/* Converts every part of `model`, repacking each geometry's parts from
Custom Edition's size to this build's in place, and records them in
`models` (the map's, or the tag bundles'); the geometry goes to `*vertices`
and `*strips`, which advance. */
static boolean custom_edition_model_convert(
	struct model *model,
	struct custom_edition_load_report const *report,
	byte const *model_data,
	struct model_vertex_uncompressed *scratch,
	struct model_vertex_compressed **vertices,
	word **strips,
	struct converted_models *models)
{
	boolean local_nodes = TEST_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit);
	/* (the renderer skins with the model's nodes, or a part's own when the
	model has more than it skins at once) */
	boolean part_palettes = model_has_many_nodes(model);
	long geometry_index;

	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		/* a part is never written over a Custom Edition part not yet read:
		this build's parts are smaller, and each is read first */
		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part source = *TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);
			struct model_geometry_part *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct model_geometry_part);

			models->parts[models->part_count++] = part;
			/* a part with local nodes names its centroid's nodes among them
			too, and the renderer places a transparent part by them */
			if (local_nodes)
			{
				source.centroid_primary_node_index = part_model_node(&source, source.centroid_primary_node_index);
				source.centroid_secondary_node_index = part_model_node(&source, source.centroid_secondary_node_index);
			}
			if (!custom_edition_model_part_convert(
				part,
				&source,
				local_nodes && !part_palettes,
				(struct model_vertex_uncompressed const *)(model_data + source.vertex_offset),
				(word const *)(model_data + report->model_index_data_offset + source.strip_offset),
				scratch,
				*vertices,
				*strips))
			{
				error(_error_silent, "custom edition: could not convert geometry %ld, part %ld",
					geometry_index, part_index);
				return FALSE;
			}
			if (part_palettes)
			{
				struct part_palette *palette = &models->palettes[models->palette_count++];

				palette->vertex_buffer = &part->vertex_buffer;
				palette->node_count = source.local_node_count;
				csmemcpy(palette->nodes, source.local_node_indices, sizeof(palette->nodes));
			}
			*vertices += source.vertex_count;
			*strips += source.strip_triangle_count + 2;
		}
	}
	/* the parts' node indices are now the model's, or their own as the
	palettes say: the game's code knows nothing of local nodes */
	model->flags &= ~FLAG(_gbxmodel_parts_have_local_nodes_bit);

	return TRUE;
}

static void structure_bsp_buffers_release(
	struct structure_bsp *structure_bsp)
{
	long lightmap_index;

	for (lightmap_index = 0; lightmap_index < structure_bsp->lightmaps.count; lightmap_index++)
	{
		struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(
			&structure_bsp->lightmaps,
			lightmap_index,
			struct structure_lightmap);
		long material_index;

		for (material_index = 0; material_index < lightmap->materials.count; material_index++)
		{
			struct structure_material *material = TAG_BLOCK_GET_ELEMENT(
				&lightmap->materials,
				material_index,
				struct structure_material);

			rasterizer_vertex_buffer_delete(&material->vertices);
			rasterizer_vertex_buffer_delete(&material->lightmap_vertices);
		}
	}

	return;
}

/* Gives `material` compressed vertices at `vertices` and buffers made from
them. Its uncompressed vertices (cache_file_formats.c checked their size and
place) stay where they are. */
/* geometry the renderer draws from: in the Xbox's contiguous memory, as the
game's own vertex and index buffers are (physical_memory_map.c), which the
renderer keeps on the GPU (d3d8_gl.c's mirror: anything outside it is sent
again at every draw); in the game's heap when that memory is spent */
static void *geometry_allocate(
	unsigned long size,
	boolean *contiguous)
{
	void *geometry = XPhysicalAlloc(size, (unsigned long)-1, 0, PAGE_READWRITE);

	*contiguous = geometry != NULL;
	if (!geometry)
	{
		error(_error_silent, "custom edition: 0x%lX bytes of geometry drawn from outside contiguous memory (slower)",
			size);
		geometry = system_malloc(size);
	}

	return geometry;
}

static void geometry_free(
	void *geometry,
	boolean contiguous)
{
	if (contiguous)
		XPhysicalFree(geometry);
	else
		system_free(geometry);
}

/* Contiguous memory kept back while a level's added tags load. They take what
they find, and what loads after them cannot do without it: the PC menus'
textures (Forge's SAVE MAP is built on those menus) and Forge's markers. Past
the menus and the markers (about 3 MB), the rest is for whatever else the
level still makes. */
enum
{
	LEVEL_CONTIGUOUS_RESERVE_BYTES = 8 * 1024 * 1024
};

static void *level_contiguous_reserve;

void level_contiguous_reserve_hold(
	void)
{
	if (!level_contiguous_reserve)
		level_contiguous_reserve = XPhysicalAlloc(LEVEL_CONTIGUOUS_RESERVE_BYTES, (unsigned long)-1, 0, PAGE_READWRITE);
}

void level_contiguous_reserve_release(
	void)
{
	if (level_contiguous_reserve)
		XPhysicalFree(level_contiguous_reserve);
	level_contiguous_reserve = NULL;
}

static boolean structure_material_convert(
	struct structure_material *material,
	struct tag_block const *surfaces,
	byte *vertices)
{
	long vertex_count = material->vertices.count;
	long lightmap_vertex_count = material->lightmap_vertices.count;
	long vertex_size = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_compressed);
	long lightmap_vertex_size = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_lightmap_compressed);
	byte *uncompressed_vertices = XBOX_POINTER(byte, material->uncompressed_vertex_data.address);
	byte *lightmap_vertices = vertices + vertex_count * vertex_size;
	boolean success = TRUE;

	/* the lightmap vertices follow the environment vertices, as object
	lights and the structure's point queries expect of the compressed ones */
	if (vertex_count)
	{
		long stride = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_uncompressed);
		long invalid = invalid_tangent_count(uncompressed_vertices, vertex_count, stride);
		byte *scratch = NULL;

		if (invalid)
		{
			struct structure_surface const *surface = xbox_pointer(surfaces->address);

			if (invalid == NONE || !surface || material->surface_count <= 0 ||
				material->surface_count > MAXIMUM_SURFACES_PER_STRUCTURE_MATERIAL ||
				material->first_surface_index < 0 ||
				material->first_surface_index > surfaces->count - material->surface_count)
				return FALSE;
			scratch = malloc(vertex_count * stride);
			if (!scratch)
			{
				error(_error_silent, "custom edition: out of memory for structure BSP tangent frames");
				return custom_edition_cache_error(_cache_file_status_out_of_memory, _resource_map_none);
			}
			csmemcpy(scratch, uncompressed_vertices, vertex_count * stride);
			if (!reconstruct_tangents(scratch, vertex_count, stride, NULL,
				surface + material->first_surface_index, material->surface_count))
			{
				free(scratch);
				return FALSE;
			}
			error(_error_silent, "custom edition: reconstructed %ld structure BSP vertex tangent frames", invalid);
		}
		rasterizer_geometry_compress_vertices(
			_rasterizer_vertex_type_environment_uncompressed,
			vertex_count,
			vertices,
			vertex_count * vertex_size,
			scratch ? scratch : uncompressed_vertices,
			vertex_count * stride);
		if (scratch)
			free(scratch);
		success = rasterizer_vertex_buffer_new(
			&material->vertices,
			_rasterizer_vertex_type_environment_compressed,
			vertex_count,
			vertices,
			vertex_count * vertex_size);
	}
	if (success && lightmap_vertex_count)
	{
		rasterizer_geometry_compress_vertices(
			_rasterizer_vertex_type_environment_lightmap_uncompressed,
			lightmap_vertex_count,
			lightmap_vertices,
			lightmap_vertex_count * lightmap_vertex_size,
			uncompressed_vertices + vertex_count * rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_uncompressed),
			lightmap_vertex_count * rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_lightmap_uncompressed));
		success = rasterizer_vertex_buffer_new(
			&material->lightmap_vertices,
			_rasterizer_vertex_type_environment_lightmap_compressed,
			lightmap_vertex_count,
			lightmap_vertices,
			lightmap_vertex_count * lightmap_vertex_size);
	}
	material->compressed_vertex_data.size = vertex_count * vertex_size + lightmap_vertex_count * lightmap_vertex_size;
	material->compressed_vertex_data.address = XBOX_ADDRESS(vertices);

	return success;
}

/* the buffers of the parts converted, and the lists of them */
static void converted_models_dispose(
	struct converted_models *models)
{
	long part_index;

	for (part_index = 0; part_index < models->part_count; part_index++)
	{
		rasterizer_triangle_buffer_delete(&models->parts[part_index]->triangle_buffer);
		rasterizer_vertex_buffer_delete(&models->parts[part_index]->vertex_buffer);
	}
	/* the game's free stops on NULL (cseries.h), and a map can fail before
	its models are converted */
	if (models->parts)
	{
		free(models->parts);
	}
	if (models->palettes)
	{
		free(models->palettes);
	}
	csmemset(models, 0, sizeof(*models));

	return;
}

/* room in `*list` (of `*capacity` elements of `element_size` bytes) for
`count` more after `used` */
static boolean list_reserve(
	void **list,
	long *capacity,
	long used,
	long count,
	unsigned long element_size)
{
	long needed = used + count;
	long grown_capacity = *capacity ? *capacity : 64;
	void *grown;

	if (count < 0 || needed < used)
	{
		return FALSE;
	}
	if (needed <= *capacity)
	{
		return TRUE;
	}
	while (grown_capacity < needed)
	{
		if (grown_capacity > 0x3FFFFFFF)
			return FALSE;
		grown_capacity *= 2;
	}
	if ((unsigned long)grown_capacity > 0x7FFFFFFFUL / element_size)
	{
		return FALSE;
	}
	grown = *list ? realloc(*list, (unsigned long)grown_capacity * element_size) :
		malloc((unsigned long)grown_capacity * element_size);
	if (!grown)
	{
		return FALSE;
	}
	*list = grown;
	*capacity = grown_capacity;

	return TRUE;
}

/* Whether each part of `model` (Custom Edition's layout) has its vertices
and strip within the `model_data_size` bytes of `model_data`: a tag
bundle's file data, which its loader checked laid out, not each part's
counts against its own. */
static boolean injected_model_parts_inside(
	struct model const *model,
	unsigned long model_data_size)
{
	long geometry_index;

	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part const *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);
			unsigned long vertex_bytes;
			unsigned long strip_bytes;

			if (part->vertex_count < 0 || part->strip_triangle_count < 0 ||
				(unsigned long)part->vertex_count > model_data_size / sizeof(struct model_vertex_uncompressed) ||
				(unsigned long)part->strip_triangle_count > model_data_size / sizeof(word))
			{
				return FALSE;
			}
			vertex_bytes = (unsigned long)part->vertex_count * sizeof(struct model_vertex_uncompressed);
			strip_bytes = ((unsigned long)part->strip_triangle_count + 2) * sizeof(word);
			if (part->vertex_offset > model_data_size - vertex_bytes ||
				strip_bytes > model_data_size || part->strip_offset > model_data_size - strip_bytes)
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}

/* ---------- public code */

boolean custom_edition_models_convert(
	byte *tag_cache,
	unsigned long loaded_bytes,
	struct custom_edition_load_report const *report,
	byte *model_data)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;
	struct model_geometry_totals totals = { 0, 0, 0, 0, 0, 0 };
	struct model_vertex_uncompressed *scratch;
	struct model_vertex_compressed *vertices;
	struct model *model;
	word *strips;
	int32_t tag_index = NONE;
	boolean success = TRUE;

	assert(!globals->models.parts && !globals->model_geometry);
	/* (every model's parts repaired before local nodes are made or any is
	verified: custom_edition_model_parts_repair) */
	while ((model = custom_edition_cache_tag_next(tag_cache, loaded_bytes, GBXMODEL_GROUP_TAG, sizeof(*model), &tag_index)) != NULL)
	{
		custom_edition_model_parts_repair(model, custom_edition_cache_tag_name(tag_cache, loaded_bytes, tag_index),
			model_data, (unsigned long)report->model_index_data_offset);
	}
	tag_index = NONE;
	/* (every model's local nodes are made before any model is verified:
	making them writes node indices into the model data, and parts of
	different models may name the same vertices there, so a model verified
	earlier could otherwise be drawn from vertices changed after its check) */
	while ((model = custom_edition_cache_tag_next(tag_cache, loaded_bytes, GBXMODEL_GROUP_TAG, sizeof(*model), &tag_index)) != NULL)
	{
		char const *name = custom_edition_cache_tag_name(tag_cache, loaded_bytes, tag_index);

		if (!custom_edition_model_prepare(model, name, report))
			return FALSE;
		if (model_has_many_nodes(model) && !TEST_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit) &&
			model->nodes.count <= MAXIMUM_NODES_PER_MODEL && model_local_nodes_make(model, model_data))
		{
			error(_error_silent, "custom edition: the model '%s', of %ld nodes, is drawn a part's nodes at a time",
				name, model->nodes.count);
		}
	}
	tag_index = NONE;
	while ((model = custom_edition_cache_tag_next(tag_cache, loaded_bytes, GBXMODEL_GROUP_TAG, sizeof(*model), &tag_index)) != NULL)
	{
		long repaired = model_strips_repair(model, report, model_data);

		if (repaired)
		{
			error(_error_silent, "custom edition: %ld strip indices of the model '%s' named vertices past their part's: those triangles are drawn as none",
				repaired, custom_edition_cache_tag_name(tag_cache, loaded_bytes, tag_index));
		}
	}
	tag_index = NONE;
	while ((model = custom_edition_cache_tag_next(tag_cache, loaded_bytes, GBXMODEL_GROUP_TAG, sizeof(*model), &tag_index)) != NULL)
	{
		/* (a model two tags share is counted, and below converted, once: its
		parts are this build's afterwards) */
		if (custom_edition_cache_tag_repeats(tag_cache, loaded_bytes, tag_index))
			continue;
		if (!custom_edition_model_verify(
			model,
			custom_edition_cache_tag_name(tag_cache, loaded_bytes, tag_index),
			report,
			model_data,
			&totals))
		{
			return FALSE;
		}
	}

	globals->models.parts = malloc((totals.part_count + 1) * sizeof(*globals->models.parts));
	globals->models.palettes = malloc((totals.many_node_part_count + 1) * sizeof(*globals->models.palettes));
	/* (totals.geometry_bytes is the vertices' and strips' room, at most
	MAXIMUM_GEOMETRY_BYTES) */
	globals->model_geometry = geometry_allocate(totals.geometry_bytes + 1, &globals->model_geometry_contiguous);
	scratch = malloc(totals.largest_part_vertex_count * sizeof(*scratch) + 1);
	if (!globals->models.parts || !globals->model_geometry || !globals->models.palettes || !scratch)
	{
		error(_error_silent, "custom edition: out of memory for the geometry of %ld model parts", totals.part_count);
		/* (the game's free, debug_free, does not take NULL) */
		if (scratch)
			free(scratch);
		return custom_edition_cache_error(_cache_file_status_out_of_memory, _resource_map_none);
	}
	vertices = (struct model_vertex_compressed *)globals->model_geometry;
	strips = (word *)(vertices + totals.vertex_count);

	tag_index = NONE;
	while (success &&
		(model = custom_edition_cache_tag_next(tag_cache, loaded_bytes, GBXMODEL_GROUP_TAG, sizeof(*model), &tag_index)) != NULL)
	{
		if (custom_edition_cache_tag_repeats(tag_cache, loaded_bytes, tag_index))
			continue;
		success = custom_edition_model_convert(model, report, model_data, scratch, &vertices, &strips,
			&globals->models);
		if (!success)
		{
			error(
				_error_silent,
				"custom edition: cannot make the buffers of the model '%s'",
				custom_edition_cache_tag_name(tag_cache, loaded_bytes, tag_index));
		}
	}
	free(scratch);
	if (success)
	{
		custom_edition_cache_tags_regroup(tag_cache, loaded_bytes, GBXMODEL_GROUP_TAG, MODELS_GROUP_TAG);
		error(
			_error_silent,
			"custom edition: %ld model parts converted (%ld vertices compressed, %ld parts drawn with their own nodes)",
			totals.part_count,
			totals.vertex_count,
			totals.many_node_part_count);
	}

	return success;
}

short custom_edition_part_palette(
	struct vertex_buffer const *vertex_buffer,
	byte const **nodes)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;
	long index;

	for (index = 0; index < globals->models.palette_count; index++)
	{
		if (globals->models.palettes[index].vertex_buffer == vertex_buffer)
		{
			*nodes = globals->models.palettes[index].nodes;
			return globals->models.palettes[index].node_count;
		}
	}
	/* (a tag bundle's model: tag_injector.c) */
	for (index = 0; index < globals->injected.palette_count; index++)
	{
		if (globals->injected.palettes[index].vertex_buffer == vertex_buffer)
		{
			*nodes = globals->injected.palettes[index].nodes;
			return globals->injected.palettes[index].node_count;
		}
	}
	/* (a mod's model of many nodes, drawn its parts' nodes at a time too:
	mod_models.c) */
	return mod_models_part_palette(vertex_buffer, nodes);
}

void custom_edition_models_dispose(
	void)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;

	converted_models_dispose(&globals->models);
	if (globals->model_geometry)
	{
		geometry_free(globals->model_geometry, globals->model_geometry_contiguous);
	}
	globals->model_geometry = NULL;

	return;
}

/* the bytes of the bundle's file data that `model`'s parts' vertices and
strips (checked inside it) take, from *low up to *high */
static void injected_model_span(
	struct model const *model,
	unsigned long *low,
	unsigned long *high)
{
	long geometry_index;

	*low = 0xFFFFFFFFUL;
	*high = 0;
	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part const *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);
			unsigned long vertex_end = part->vertex_offset +
				(unsigned long)part->vertex_count * sizeof(struct model_vertex_uncompressed);
			unsigned long strip_end = part->strip_offset + ((unsigned long)part->strip_triangle_count + 2) * sizeof(word);

			*low = MIN(*low, MIN(part->vertex_offset, part->strip_offset));
			*high = MAX(*high, MAX(vertex_end, strip_end));
		}
	}
	if (*low > *high)
		*low = *high;

	return;
}

/* the parts' vertices and strips named from `low` on */
static void injected_model_rebase(
	struct model *model,
	unsigned long low)
{
	long geometry_index;

	for (geometry_index = 0; geometry_index < model->geometries.count; geometry_index++)
	{
		struct model_geometry const *geometry = TAG_BLOCK_GET_ELEMENT(
			&model->geometries,
			geometry_index,
			struct model_geometry);
		long part_index;

		for (part_index = 0; part_index < geometry->parts.count; part_index++)
		{
			struct custom_edition_model_part *part = TAG_BLOCK_GET_ELEMENT(
				&geometry->parts,
				part_index,
				struct custom_edition_model_part);

			part->vertex_offset -= low;
			part->strip_offset -= low;
		}
	}

	return;
}

/* the model's geometry made from model_data, where its parts' vertices and
strips are */
static boolean injected_model_convert(
	struct model *model,
	char const *name,
	byte *model_data)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;
	struct model_geometry_totals totals = { 0, 0, 0, 0, 0, 0 };
	struct custom_edition_load_report report;
	struct injected_geometry *injected;
	struct model_vertex_uncompressed *scratch;
	struct model_vertex_compressed *vertices;
	word *strips;
	boolean success;
	long first_part;
	long first_palette;

	/* (its strips at their offsets in model_data itself) */
	csmemset(&report, 0, sizeof(report));
	custom_edition_model_parts_repair(model, name, model_data, 0);
	if (model_has_many_nodes(model) && !TEST_FLAG(model->flags, _gbxmodel_parts_have_local_nodes_bit) &&
		model->nodes.count <= MAXIMUM_NODES_PER_MODEL && model_local_nodes_make(model, model_data))
	{
		error(_error_silent, "tag injector: the model '%s', of %ld nodes, is drawn a part's nodes at a time",
			name, model->nodes.count);
	}
	custom_edition_model_part_shaders_bound(model, name);
	if (!custom_edition_model_verify(model, name, &report, model_data, &totals))
	{
		return FALSE;
	}
	if (!list_reserve((void **)&globals->injected.parts, &globals->injected_part_capacity,
			globals->injected.part_count, totals.part_count, sizeof(*globals->injected.parts)) ||
		!list_reserve((void **)&globals->injected.palettes, &globals->injected_palette_capacity,
			globals->injected.palette_count, totals.many_node_part_count, sizeof(*globals->injected.palettes)) ||
		!list_reserve((void **)&globals->injected_geometries, &globals->injected_geometry_capacity,
			globals->injected_geometry_count, 1, sizeof(*globals->injected_geometries)))
	{
		error(_error_silent, "tag injector: out of memory for the model '%s'", name);
		return FALSE;
	}
	injected = &globals->injected_geometries[globals->injected_geometry_count];
	/* (in the heap: the part's buffers copy these into contiguous memory, and
	it is those that are drawn. Here too they would take it twice) */
	injected->geometry = system_malloc(totals.geometry_bytes + 1);
	injected->contiguous = FALSE;
	scratch = malloc(totals.largest_part_vertex_count * sizeof(*scratch) + 1);
	if (!injected->geometry || !scratch)
	{
		error(_error_silent, "tag injector: out of memory for the geometry of the model '%s'", name);
		if (injected->geometry)
			geometry_free(injected->geometry, injected->contiguous);
		if (scratch)
			free(scratch);
		return FALSE;
	}
	globals->injected_geometry_count++;
	vertices = (struct model_vertex_compressed *)injected->geometry;
	strips = (word *)(vertices + totals.vertex_count);
	first_part = globals->injected.part_count;
	first_palette = globals->injected.palette_count;
	success = custom_edition_model_convert(model, &report, model_data, scratch, &vertices, &strips,
		&globals->injected);
	free(scratch);
	if (!success)
	{
		long part_index;

		error(_error_silent, "tag injector: cannot make the buffers of the model '%s'", name);
		/* (the parts it made before the one that failed let go, and out of
		the lists: the model is left out, and its bundle's tags with it. Kept,
		their buffers took the memory the next models need (a browser's, a
		phone's), and the list named parts of a tag never played) */
		for (part_index = first_part; part_index < globals->injected.part_count; part_index++)
		{
			rasterizer_triangle_buffer_delete(&globals->injected.parts[part_index]->triangle_buffer);
			rasterizer_vertex_buffer_delete(&globals->injected.parts[part_index]->vertex_buffer);
		}
		globals->injected.part_count = first_part;
		globals->injected.palette_count = first_palette;
		globals->injected_geometry_count--;
		geometry_free(injected->geometry, injected->contiguous);
		injected->geometry = NULL;
	}

	return success;
}

boolean custom_edition_injected_model_convert(
	struct model *model,
	char const *name,
	unsigned long model_data_size,
	custom_edition_model_data_read_proc read,
	void *context)
{
	unsigned long low;
	unsigned long high;
	byte *model_data;
	boolean success;

	if (!injected_model_parts_inside(model, model_data_size))
	{
		error(_error_silent, "tag injector: the model '%s' names vertices or strips its bundle has not got", name);
		return FALSE;
	}
	/* (its vertices and strips read for it alone, and let go once made the
	game's: the bundle's file data stays in its file) */
	injected_model_span(model, &low, &high);
	model_data = malloc(high - low + 1);
	if (!model_data)
	{
		error(_error_silent, "tag injector: out of memory for the vertices of the model '%s'", name);
		return FALSE;
	}
	if (!read(context, low, high - low, model_data))
	{
		error(_error_silent, "tag injector: cannot read the vertices of the model '%s'", name);
		free(model_data);
		return FALSE;
	}
	injected_model_rebase(model, low);
	success = injected_model_convert(model, name, model_data);
	free(model_data);

	return success;
}

void custom_edition_injected_models_dispose(
	void)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;
	long index;

	converted_models_dispose(&globals->injected);
	for (index = 0; index < globals->injected_geometry_count; index++)
	{
		geometry_free(globals->injected_geometries[index].geometry, globals->injected_geometries[index].contiguous);
	}
	if (globals->injected_geometries)
	{
		free(globals->injected_geometries);
	}
	globals->injected_geometries = NULL;
	globals->injected_geometry_count = 0;
	globals->injected_geometry_capacity = 0;
	globals->injected_part_capacity = 0;
	globals->injected_palette_capacity = 0;

	return;
}

boolean custom_edition_structure_bsp_load(
	struct structure_bsp *structure_bsp)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;
	long vertex_size = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_compressed);
	long lightmap_vertex_size = rasterizer_geometry_get_vertex_size(_rasterizer_vertex_type_environment_lightmap_compressed);
	unsigned long vertices_size = 0;
	unsigned long vertices_offset = 0;
	boolean success = TRUE;
	boolean too_large = FALSE;
	long lightmap_index;

	assert(!globals->structure_bsp);
	/* the Custom Edition buffer fields name nothing in this process: every
	material starts with none, so that a failure releases only what was
	made (cache_file_formats.c checked the counts and sizes) */
	for (lightmap_index = 0; lightmap_index < structure_bsp->lightmaps.count; lightmap_index++)
	{
		struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(
			&structure_bsp->lightmaps,
			lightmap_index,
			struct structure_lightmap);
		long material_index;

		for (material_index = 0; material_index < lightmap->materials.count; material_index++)
		{
			struct structure_material *material = TAG_BLOCK_GET_ELEMENT(
				&lightmap->materials,
				material_index,
				struct structure_material);
			long vertex_count = material->vertices.count;
			long lightmap_vertex_count = material->lightmap_vertices.count;

			csmemset(&material->vertices, 0, sizeof(material->vertices));
			csmemset(&material->lightmap_vertices, 0, sizeof(material->lightmap_vertices));
			material->vertices.type = _rasterizer_vertex_type_environment_compressed;
			material->vertices.count = vertex_count;
			material->lightmap_vertices.type = _rasterizer_vertex_type_environment_lightmap_compressed;
			material->lightmap_vertices.count = lightmap_vertex_count;
			/* (every material is still emptied when the sizes are past the
			most there is room for, so that the failure releases nothing) */
			if (!too_large &&
				(!geometry_bytes_add(&vertices_size, (unsigned long)vertex_count, (unsigned long)vertex_size, 0) ||
				!geometry_bytes_add(&vertices_size, (unsigned long)lightmap_vertex_count, (unsigned long)lightmap_vertex_size, 0)))
			{
				too_large = TRUE;
			}
		}
	}

	globals->structure_bsp = structure_bsp;
	if (too_large)
	{
		error(_error_silent, "custom edition: the structure BSP's materials take more than 0x%X bytes of vertices",
			MAXIMUM_GEOMETRY_BYTES);
		custom_edition_structure_bsp_unload();
		return custom_edition_load_refuse("The level exceeds the geometry size limit. See debug.txt for details.");
	}
	/* (in Xbox memory either way: the material points at them by Xbox address) */
	globals->structure_bsp_vertices = geometry_allocate(vertices_size + 1,
		&globals->structure_bsp_vertices_contiguous);
	if (!globals->structure_bsp_vertices)
	{
		error(_error_silent, "custom edition: out of memory for 0x%lX bytes of structure BSP vertices", vertices_size);
		custom_edition_structure_bsp_unload();
		return custom_edition_cache_error(_cache_file_status_out_of_memory, _resource_map_none);
	}
	for (lightmap_index = 0; success && lightmap_index < structure_bsp->lightmaps.count; lightmap_index++)
	{
		struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(
			&structure_bsp->lightmaps,
			lightmap_index,
			struct structure_lightmap);
		long material_index;

		for (material_index = 0; success && material_index < lightmap->materials.count; material_index++)
		{
			struct structure_material *material = TAG_BLOCK_GET_ELEMENT(
				&lightmap->materials,
				material_index,
				struct structure_material);

			map_loading_pulse();
			success = structure_material_convert(material, &structure_bsp->surfaces,
				globals->structure_bsp_vertices + vertices_offset);
			if (!success)
				error(_error_silent, "custom edition: could not convert lightmap %ld, material %ld",
					lightmap_index, material_index);
			else
				vertices_offset += material->compressed_vertex_data.size;
		}
	}
	if (success)
	{
		error(
			_error_silent,
			"custom edition: the structure BSP lit by bitmap tag 0x%08lX has its vertices compressed (0x%lX bytes)",
			(unsigned long)structure_bsp->lightmap_group.index,
			vertices_size);
	}
	else
	{
		error(_error_silent, "custom edition: cannot make the buffers of the structure BSP's materials");
		custom_edition_structure_bsp_unload();
		return custom_edition_cache_error(_cache_file_status_bad_structure_bsp_geometry, _resource_map_none);
	}

	return success;
}

void custom_edition_structure_bsp_unload(
	void)
{
	struct custom_edition_geometry_globals *globals = &custom_edition_geometry_globals;

	if (globals->structure_bsp)
	{
		structure_bsp_buffers_release(globals->structure_bsp);
		/* (none when the load failed before they were made) */
		if (globals->structure_bsp_vertices)
			geometry_free(globals->structure_bsp_vertices, globals->structure_bsp_vertices_contiguous);
		globals->structure_bsp = NULL;
		globals->structure_bsp_vertices = NULL;
	}

	return;
}
