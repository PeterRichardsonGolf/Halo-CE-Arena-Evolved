/*
TAG_VALIDATE.C

A map's tags checked against their groups' schemas (tag_schema.h) as they
load, before anything else reads them (scenario_tags_load, and each
structure bsp as it loads: cache_files.c), so that the game can trust what
it reads in them as it trusted its own maps.

The game reads a map's tag data straight into the tag cache and uses it as
its structures: every pointer, count, index and enum in it is the map's,
and the game writes runtime values into tags as it runs. So each tag is
walked once through its group's schema:
- every block's and data's bytes must lie in the tags (or the bsp) and
  overlap no other's, which a map of the game's tools never does: a map
  whose tags overlap could have a runtime value the game writes to one tag
  change a pointer in another. Each one's bytes are marked as they are
  checked (a bit a byte, the claims below), so that the walk also never
  visits a byte twice: a map whose blocks point at each other cannot make
  it take longer than its size;
- counts are cut to what the game has room for, indices, enums and tags
  past what they name are corrected, runtime values reset (tag_schema.h);
- then, once every tag has been through it, the checks that look at other
  tags or at graphs (a bsp's nodes, a model's) run, and a tag's name that
  lies in any tag's bytes, where what is written could end it elsewhere,
  is none.
A map is refused if any pointer is wrong; anything else is corrected and
logged, and the map plays.

The validator is the game's only reader of a map that is not the game's own
data (a map made by other tools, downloaded, or converted from another
format): it reads nothing but the tags it is given, so tools/map_validate.c
runs it alone on a map file.

A Halo Custom Edition map's tags are checked the same way, once its loader
has read them into their own tag cache and made them this build's where only
their bytes differ (port/linux/game/cache_file_formats.c): its tag header has
no vertex or index buffers, its pixels and samples are in several files, and
its models are gbxmodels, whose parts keep their geometry in the map's model
data and which the game takes as models (tag_schema_custom_edition_groups).
*/

/* ---------- headers */

#include "cseries.h"
#include "cache/physical_memory_map.h"
#include "tag_schema.h"
#include "halo_port_window.h"
#include "mcc_tag_validate.h" /* MCC callbacks have an independent context. */

#include <limits.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* NULL for Xbox/Custom Edition and in the asset-free standalone validator. */
struct mcc_validation_dispatch const *mcc_validation_callbacks;

/* ---------- constants */

enum
{
	TAG_HEADER_SIGNATURE = 'tags',
	STRUCTURE_BSP_HEADER_SIGNATURE = 'sbsp',
	STRUCTURE_BSP_GROUP_TAG = 'sbsp',

	/* a vertex or index buffer in a header (a D3DResource: Common, Data,
	Lock) */
	BUFFER_SIZE = 12,

	/* how deep blocks go in a schema (the deepest are 6 or 7) */
	MAXIMUM_VALIDATION_DEPTH = 32,
	/* the longest a tag's name is, with its terminator (Halo's tools' paths:
	the game's buffers for them, game_state.c's, objects.c's, are this
	size) */
	MAXIMUM_TAG_NAME_LENGTH = 256,

	/* how many corrections are logged one by one, for each map or bsp */
	MAXIMUM_LOGGED_CORRECTIONS = 64,
	MAXIMUM_MESSAGE_LENGTH = 512,

	/* the claims: a bit for each byte of the largest tag cache */
	CLAIM_BITS = 32,
	CLAIM_WORDS = TAG_VALIDATE_MAXIMUM_TAG_CACHE_SIZE / CLAIM_BITS,

	/* a Custom Edition map's models (cache_file_formats.c) */
	GBXMODEL_GROUP_TAG = 'mod2',
	MODEL_GROUP_TAG = 'mode',
	TRANSPARENT_CHICAGO_EXTENDED_GROUP_TAG = 'scex',
	TRANSPARENT_CHICAGO_GROUP_TAG = 'schi',
};

/* the passes of the walk over a tag */
enum
{
	/* blocks' and data's counts and bytes */
	_pass_extents,
	/* indices, enums, tags, strings and runtime values */
	_pass_values,
	/* (into each block's elements, which take the same passes) */
	/* the checks (tag_schema_check_proc), after every tag's other passes */
	_pass_checks,
};

/* ---------- macros */

/* Where the host could not put the memory window where the game expects it
(Android, the Switch: port/linux/include/halo_port_window.h), a map's
addresses are where the tags were linked, not where they were read. The
validator is what follows every one of them, so it moves each in place as it
reads it, before checking or following it: the tags are then this process's
(the game's accessors, TAG_BLOCK_ADDRESS and the rest, leave a moved address
as it is). A Custom Edition map's move too where its tag cache is not at
0x40440000 (PORT_WINDOW_REBASE), and are otherwise left alone. */
#if defined(HALO_ANDROID) || defined(HALO_MOVABLE_WINDOW)
#define VALIDATE_MOVE(pointer) ((pointer) = PORT_WINDOW_REBASE(pointer))
#else
#define VALIDATE_MOVE(pointer) ((void)0)
#endif

/* the definition pointers of blocks' last elements left as they are
(claim_trailing_definition) */
#define MAXIMUM_KEPT_DEFINITIONS 256

/* ---------- structures */

/* a tag in the header's table (cache_files.c's struct
cache_file_tag_instance) */
struct tag_validate_instance
{
	unsigned long group_tag;
	unsigned long parent_group_tags[2];
	long tag_index;
	XPTR(char) name;
	XPTR(void) base_address;
	unsigned long unused[2];
};

/* the tags' header (cache_files.c's struct cache_file_tag_header) */
struct tag_validate_header
{
	XPTR(struct tag_validate_instance) instances;
	long scenario_tag_index;
	unsigned long checksum;
	long tag_count;
	long vertex_buffer_count;
	XPTR(byte) vertex_buffers;
	long index_buffer_count;
	XPTR(byte) index_buffers;
	unsigned long signature;
};

/* a bsp's header (cache_files.c's struct cache_file_structure_bsp_header):
its second buffers are its lightmaps' vertex buffers
(structure_bsp_header_register_vertex_buffers), which the validator keeps
as a header's index buffers */
struct tag_validate_structure_bsp_header
{
	XPTR(void) base_address;
	long vertex_buffer_count;
	XPTR(byte) vertex_buffers;
	long index_buffer_count;
	XPTR(byte) index_buffers;
	unsigned long signature;
};

/* a Custom Edition map's tags' header: its model data is in the file, and it
has no buffers */
struct tag_validate_custom_edition_header
{
	XPTR(struct tag_validate_instance) instances;
	long scenario_tag_index;
	unsigned long checksum;
	long tag_count;
	long model_part_count;
	long model_vertex_data_offset;
	long model_part_count_again;
	long model_index_data_offset;
	long model_data_size;
	unsigned long signature;
};

typedef char verify_tag_validate_maximum_tag_cache_size[TAG_CACHE_SIZE <= TAG_VALIDATE_MAXIMUM_TAG_CACHE_SIZE ? 1 : -1];
typedef char verify_tag_validate_instance_size[sizeof(struct tag_validate_instance) == 0x20 ? 1 : -1];
typedef char verify_tag_validate_custom_edition_header_size[
	sizeof(struct tag_validate_custom_edition_header) == 0x28 ? 1 : -1];
typedef char verify_tag_validate_header_size[sizeof(struct tag_validate_header) == 0x24 ? 1 : -1];
typedef char verify_tag_validate_structure_bsp_header_size[
	sizeof(struct tag_validate_structure_bsp_header) == 0x18 ? 1 : -1];

/* an element being walked: its bytes, its definition, and where it is (for
messages) */
struct tag_validation_frame
{
	byte *base;
	struct tag_schema_definition const *definition;
	char const *field_name;
	long element_index;
};

struct tag_validation
{
	/* what the pointers being checked may point into */
	byte *region;
	unsigned long region_size;
	/* the header whose vertex and index buffers models (or the bsp) use */
	byte *vertex_buffers;
	long vertex_buffer_count;
	byte *index_buffers;
	long index_buffer_count;

	long tag_index;
	short pass;
	boolean refused;
	long corrections;

	struct tag_validation_frame frames[MAXIMUM_VALIDATION_DEPTH];
	short depth;
	/* the structure the field being checked is in (TAG_SCHEMA_STRUCTURE) */
	byte *structure;
	char const *field_name;
};

/* ---------- globals */

static struct
{
	/* the tags last checked (tag_validate_tags), in a tag cache of
	tag_cache_size bytes */
	struct tag_validate_header *header;
	long tag_data_size;
	unsigned long tag_cache_size;
	/* where their data in files may be: a map's file, or a Custom Edition
	map's files */
	struct tag_validate_file_range file_ranges[MAXIMUM_TAG_VALIDATE_FILE_RANGES];
	short file_range_count;
	boolean custom_edition;
	boolean local_placements;
	char map_name[64];
	long corrections;
	/* blocks and data accepted as another's (claim_extent) */
	long shared_extents;
	long refused_group;
	/* blocks' last elements' definition pointers that are the next tag's
	bytes (claim_trailing_definition): left as they are */
	void const *kept_definitions[MAXIMUM_KEPT_DEFINITIONS];
	short kept_definition_count;
} tag_validate_globals;

/* a bit for each byte of the tag cache that a tag's root, block or data
holds: on the heap, made when a map is first checked (tag_validate_begin's
caller below), not in the game's image (Android's room for it is full) */
static unsigned long *tag_validate_claims;

/* the claims made, once: the C library's calloc, (calloc), kept for the
whole run */
static void tag_validate_claims_make(void)
{
	if (tag_validate_claims)
		return;
	tag_validate_claims = (unsigned long *)(calloc)(CLAIM_WORDS, sizeof(unsigned long));
	if (!tag_validate_claims)
	{
		/* (no log: this is the tag tools' too, tools/ce_tags.c, which have
		no platform layer) */
		(abort)();
	}
}

/* (in the Xbox address space on the 64-bit builds, where the tags' pointers
are Xbox addresses: made once, on the game's heap) */
#ifdef HALO_64BIT
static char *empty_name_get(void)
{
	static char *name;

	if (!name)
	{
		name = malloc(1);
		if (!name)
			(abort)();
		name[0] = 0;
	}

	return name;
}
#define EMPTY_NAME (empty_name_get())
#else
static char const tag_validate_empty_name[] = "";
#define EMPTY_NAME tag_validate_empty_name
#endif

/* a header's tag table, as a pointer */
#define HEADER_INSTANCES(header) ((struct tag_validate_instance *)xbox_pointer((header)->instances))

/* ---------- prototypes */

static void validate_element(struct tag_validation *validation, byte *base,
	struct tag_schema_definition const *definition, char const *field_name, long element_index);
static void validate_fields(struct tag_validation *validation, byte *base,
	struct tag_schema_definition const *definition);
static void validation_begin(struct tag_validation *validation, void *tag_header, long tag_data_size,
	unsigned long tag_cache_size, boolean custom_edition, char const *map_name);

/* ---------- private code */

static struct tag_schema_group const *schema_group_get(
	unsigned long group_tag)
{
	struct tag_schema_group const *const *list;

	/* (a Custom Edition map's groups laid out otherwise come first) */
	if (tag_validate_globals.custom_edition)
	{
		struct tag_schema_group const *group;

		for (group = tag_schema_custom_edition_groups; group->group_tag; group++)
		{
			if (group->group_tag == group_tag)
				return group;
		}
	}

	for (list = tag_schema_group_lists; *list; list++)
	{
		struct tag_schema_group const *group;

		for (group = *list; group->group_tag; group++)
		{
			if (group->group_tag == group_tag)
				return group;
		}
	}

	return NULL;
}

static char *tag_to_text(
	unsigned long group_tag,
	char text[5])
{
	short index;

	for (index = 0; index < 4; index++)
	{
		char c = (char)(group_tag >> (8 * (3 - index)));

		text[index] = c >= ' ' && c < 0x7F ? c : '?';
	}
	text[4] = 0;

	return text;
}

/* the name of tag_index, if it has one in the tags */
static char const *tag_name(
	long tag_index)
{
	struct tag_validate_header *header = tag_validate_globals.header;
	short absolute_index = (short)tag_index;
	char const *name;
	unsigned long offset;

	if (!header || absolute_index < 0 || absolute_index >= header->tag_count)
		return "?";
	name = xbox_pointer(HEADER_INSTANCES(header)[absolute_index].name);
	if (name == EMPTY_NAME)
		return name;
	offset = (unsigned long)(POINTER_BITS(name) - POINTER_BITS(header));
	if (POINTER_BITS(name) < POINTER_BITS(header) || offset >= (unsigned long)tag_validate_globals.tag_data_size ||
		!memchr(name, 0, tag_validate_globals.tag_data_size - offset))
	{
		return "?";
	}

	return name;
}

/* where the field being checked is: tag 'name' (grou): block[3].field */
static void validation_where(
	struct tag_validation *validation,
	char *where,
	size_t size)
{
	struct tag_validate_header *header = tag_validate_globals.header;
	short absolute_index = (short)validation->tag_index;
	char group[5] = "?";
	size_t length;
	short depth;

	if (header && absolute_index >= 0 && absolute_index < header->tag_count)
		tag_to_text(HEADER_INSTANCES(header)[absolute_index].group_tag, group);
	snprintf(where, size, "tag '%s' (%s): ", tag_name(validation->tag_index), group);
	for (depth = 1; depth < validation->depth; depth++)
	{
		length = strlen(where);
		snprintf(where + length, size - length, "%s[%ld].",
			validation->frames[depth].field_name, validation->frames[depth].element_index);
	}
	length = strlen(where);
	snprintf(where + length, size - length, "%s", validation->field_name ? validation->field_name : "");
}

static void validation_message(
	struct tag_validation *validation,
	char const *what,
	char const *format,
	va_list arguments)
{
	char message[MAXIMUM_MESSAGE_LENGTH];
	size_t length;

	snprintf(message, sizeof(message), "the map '%s' %s: ", tag_validate_globals.map_name, what);
	length = strlen(message);
	validation_where(validation, message + length, sizeof(message) - length);
	length = strlen(message);
	snprintf(message + length, sizeof(message) - length, " ");
	length = strlen(message);
	vsnprintf(message + length, sizeof(message) - length, format, arguments);
	tag_validate_report(message);
}

/* whether size bytes at address lie in the region being checked */
static boolean region_contains(
	struct tag_validation *validation,
	void const *address,
	unsigned long size)
{
	unsigned long offset = (unsigned long)(POINTER_BITS(address) - POINTER_BITS(validation->region));

	return POINTER_BITS(address) >= POINTER_BITS(validation->region) &&
		offset <= validation->region_size &&
		size <= validation->region_size - offset;
}

/* marks size bytes at address (in the tag cache, as the region is) as a
tag's: FALSE if any of them already were */
static boolean claim(
	void const *address,
	unsigned long size)
{
	byte const *tag_cache = (byte const *)tag_validate_globals.header;
	unsigned long first = (unsigned long)((byte const *)address - tag_cache);
	unsigned long end = first + size;
	unsigned long bit;

	if (!size)
		return TRUE;
	if (first > tag_validate_globals.tag_cache_size || size > tag_validate_globals.tag_cache_size - first)
		return FALSE;

	/* (whole words where they can be) */
	bit = first;
	while (bit < end)
	{
		unsigned long *word = &tag_validate_claims[bit / CLAIM_BITS];

		if (bit % CLAIM_BITS == 0 && end - bit >= CLAIM_BITS)
		{
			if (*word)
				return FALSE;
			*word = 0xFFFFFFFFUL;
			bit += CLAIM_BITS;
		}
		else
		{
			unsigned long mask = 1UL << (bit % CLAIM_BITS);

			if (*word & mask)
				return FALSE;
			*word |= mask;
			bit++;
		}
	}

	return TRUE;
}

/* unclaims the size bytes at the tag cache's offset first (a bsp's, as
another loads in its place) */
static void unclaim(
	unsigned long first,
	unsigned long size)
{
	unsigned long end = first + size;
	unsigned long bit;

	if (first > tag_validate_globals.tag_cache_size || size > tag_validate_globals.tag_cache_size - first)
		return;
	for (bit = first; bit < end; )
	{
		if (bit % CLAIM_BITS == 0 && end - bit >= CLAIM_BITS)
		{
			tag_validate_claims[bit / CLAIM_BITS] = 0;
			bit += CLAIM_BITS;
		}
		else
		{
			tag_validate_claims[bit / CLAIM_BITS] &= ~(1UL << (bit % CLAIM_BITS));
			bit++;
		}
	}
}

/* Each block and data claimed, by where it starts. Map tools that fold
identical blocks together (Phantom-Zone's ui strings) leave tags whose
blocks or data are the same bytes as another's, which Halo PC reads as each
tag's own. Such a block is accepted where it starts where an earlier one of
the same kind (a block's element definition, a data's field) starts, and
holds no more than it: every byte of it was claimed, and is walked again as
this tag's (the walk's corrections leave what they corrected as it is, and
an address already moved is not moved again: halo_port_window.h). A block
that overlaps another anywhere else is still refused. On the heap, grown
as it fills; with no room it notes nothing, and shared blocks are refused
as before. */
struct tag_validate_extent
{
	/* the tag cache's offset of its first byte, plus one (0: an empty slot) */
	unsigned long first_plus_one;
	unsigned long size;
	void const *kind;
};

static struct
{
	struct tag_validate_extent *entries;
	/* a power of two, or 0 */
	unsigned long capacity;
	unsigned long count;
} tag_validate_extents;

#define MINIMUM_EXTENT_CAPACITY 0x4000UL

static struct tag_validate_extent *extent_slot(
	struct tag_validate_extent *entries,
	unsigned long capacity,
	unsigned long first)
{
	unsigned long index = (first * 2654435761UL) & (capacity - 1);

	while (entries[index].first_plus_one && entries[index].first_plus_one != first + 1)
		index = (index + 1) & (capacity - 1);

	return &entries[index];
}

/* the extents into a table of `capacity` slots, those starting before
`limit` kept: FALSE, with the table as it was, when there is no room */
static boolean extents_rebuild(
	unsigned long capacity,
	unsigned long limit)
{
	struct tag_validate_extent *entries = (struct tag_validate_extent *)(calloc)(capacity, sizeof(*entries));
	unsigned long count = 0;
	unsigned long index;

	if (!entries)
		return FALSE;
	for (index = 0; index < tag_validate_extents.capacity; index++)
	{
		struct tag_validate_extent const *extent = &tag_validate_extents.entries[index];

		if (extent->first_plus_one && extent->first_plus_one - 1 < limit)
		{
			*extent_slot(entries, capacity, extent->first_plus_one - 1) = *extent;
			count++;
		}
	}
	if (tag_validate_extents.entries)
		(free)(tag_validate_extents.entries);
	tag_validate_extents.entries = entries;
	tag_validate_extents.capacity = capacity;
	tag_validate_extents.count = count;

	return TRUE;
}

/* every extent forgotten (a new map's tags) */
static void extents_clear(void)
{
	if (tag_validate_extents.entries)
		memset(tag_validate_extents.entries, 0, tag_validate_extents.capacity * sizeof(*tag_validate_extents.entries));
	tag_validate_extents.count = 0;
}

/* the extents of the bsp's bytes forgotten (another bsp loads there) */
static void extents_forget_from(
	unsigned long limit)
{
	if (tag_validate_extents.count && !extents_rebuild(tag_validate_extents.capacity, limit))
		extents_clear();
}

static unsigned long tag_cache_offset_of(
	void const *address)
{
	return (unsigned long)((byte const *)address - (byte const *)tag_validate_globals.header);
}

static struct tag_validate_extent const *extent_find(
	void const *address)
{
	struct tag_validate_extent const *extent;

	if (!tag_validate_extents.count)
		return NULL;
	extent = extent_slot(tag_validate_extents.entries, tag_validate_extents.capacity, tag_cache_offset_of(address));

	return extent->first_plus_one ? extent : NULL;
}

static void extent_note(
	void const *address,
	unsigned long size,
	void const *kind)
{
	struct tag_validate_extent *extent;

	if ((tag_validate_extents.count + 1) * 2 > tag_validate_extents.capacity &&
		!extents_rebuild(tag_validate_extents.capacity ? tag_validate_extents.capacity * 2 : MINIMUM_EXTENT_CAPACITY,
			ULONG_MAX))
	{
		return;
	}
	extent = extent_slot(tag_validate_extents.entries, tag_validate_extents.capacity, tag_cache_offset_of(address));
	if (!extent->first_plus_one)
		tag_validate_extents.count++;
	extent->first_plus_one = tag_cache_offset_of(address) + 1;
	extent->size = size;
	extent->kind = kind;
}

/* claims a block's or data's size bytes at address (of `kind`), or accepts
them as an earlier one's (above) */
static boolean claim_extent(
	void const *address,
	unsigned long size,
	void const *kind)
{
	struct tag_validate_extent const *earlier;

	if (!size)
		return TRUE;
	if (claim(address, size))
	{
		extent_note(address, size, kind);
		return TRUE;
	}
	earlier = extent_find(address);
	if (earlier && earlier->kind == kind && size <= earlier->size)
	{
		tag_validate_globals.shared_extents++;
		return TRUE;
	}

	return FALSE;
}

/* port: whether a definition's elements end with a block's or data's
definition pointer (which nothing reads at run time) */
static boolean definition_ends_with_definition_pointer(
	struct tag_schema_definition const *definition)
{
	struct tag_schema_field const *field;

	for (field = definition->fields; field && field->type != _tag_schema_terminator; field++)
	{
		if ((field->type == _tag_schema_block || field->type == _tag_schema_data ||
				field->type == _tag_schema_file_data) &&
			field->offset + (long)field->size * (field->count > 0 ? field->count : 1) == definition->size)
		{
			return TRUE;
		}
	}
	return FALSE;
}

/* whether any of size bytes at address is claimed (nothing claimed by it) */
static boolean claimed_any(
	void const *address,
	unsigned long size)
{
	byte const *tag_cache = (byte const *)tag_validate_globals.header;
	unsigned long first = (unsigned long)((byte const *)address - tag_cache);
	unsigned long bit;

	if (first > tag_validate_globals.tag_cache_size || size > tag_validate_globals.tag_cache_size - first)
		return TRUE;
	for (bit = first; bit < first + size; bit++)
	{
		if (tag_validate_claims[bit / CLAIM_BITS] & (1UL << (bit % CLAIM_BITS)))
			return TRUE;
	}
	return FALSE;
}

/* port: a Custom Edition map's block whose last element's last 4 bytes, a
definition pointer, are the next tag's first (forge1,8's ustr
var_kill_penalty: a packer that overlapped what Halo PC never reads): its
bytes up to them claimed, and that pointer left as it is. FALSE if the block
is not one */
static boolean claim_trailing_definition(
	struct tag_validation *validation,
	struct tag_block const *block,
	struct tag_schema_definition const *definition)
{
	unsigned long size = (unsigned long)block->count * (unsigned long)definition->size;
	byte const *trailing = (byte const *)xbox_pointer(block->address) + size - 4;

	if (!tag_validate_globals.custom_edition || block->count <= 0 || size <= 4 ||
		!claimed_any(trailing, 4) ||
		tag_validate_globals.kept_definition_count >= MAXIMUM_KEPT_DEFINITIONS ||
		!definition_ends_with_definition_pointer(definition) ||
		claimed_any(xbox_pointer(block->address), size - 4) ||
		!claim(xbox_pointer(block->address), size - 4))
	{
		return FALSE;
	}
	extent_note(xbox_pointer(block->address), size - 4, definition);
	tag_validate_globals.kept_definitions[tag_validate_globals.kept_definition_count++] = trailing;
	tag_validate_correct(validation, "has %ld elements of %ld bytes at %08lx, the last 4 of them another's: kept",
		block->count, definition->size, (unsigned long)block->address);
	return TRUE;
}

/* port: whether a block's or data's definition pointer is another tag's
bytes (claim_trailing_definition): not to be written */
static boolean definition_kept(
	void const *definition_pointer)
{
	short index;

	for (index = 0; index < tag_validate_globals.kept_definition_count; index++)
	{
		if (tag_validate_globals.kept_definitions[index] == definition_pointer)
			return TRUE;
	}
	return FALSE;
}

/* whether a string ends in the region, or in the tags (where a bsp's tag
references' names are) */
static boolean string_valid(
	struct tag_validation *validation,
	char const *string)
{
	byte const *tags = (byte const *)tag_validate_globals.header;
	unsigned long offset = (unsigned long)(POINTER_BITS(string) - POINTER_BITS(validation->region));
	unsigned long tags_offset = (unsigned long)(POINTER_BITS(string) - POINTER_BITS(tags));

	/* (the name a nameless tag or reference is given) */
	if (string == EMPTY_NAME)
		return TRUE;
	/* (and no longer than a tag's path is, MAXIMUM_TAG_NAME_LENGTH: the
	game copies and formats names into buffers of that size) */
	if (region_contains(validation, string, 1))
	{
		return memchr(string, 0, MIN(validation->region_size - offset, (unsigned long)MAXIMUM_TAG_NAME_LENGTH)) !=
			NULL;
	}
	if (tags && POINTER_BITS(string) >= POINTER_BITS(tags) &&
		tags_offset < (unsigned long)tag_validate_globals.tag_data_size)
	{
		return memchr(string, 0, MIN(tag_validate_globals.tag_data_size - tags_offset,
			(unsigned long)MAXIMUM_TAG_NAME_LENGTH)) != NULL;
	}

	return FALSE;
}

/* the tag tag_index names, if it is one of the map's: NULL otherwise */
static struct tag_validate_instance *instance_get(
	long tag_index)
{
	struct tag_validate_header *header = tag_validate_globals.header;
	short absolute_index = (short)tag_index;
	struct tag_validate_instance *instance;

	if (!header || tag_index == NONE || absolute_index < 0 || absolute_index >= header->tag_count)
		return NULL;
	instance = &HEADER_INSTANCES(header)[absolute_index];

	return instance->tag_index == tag_index ? instance : NULL;
}

/* whether a tag is of one of groups (a list ending with 0; NULL for any) */
static boolean instance_in_groups(
	struct tag_validate_instance const *instance,
	unsigned long const *groups)
{
	if (!groups)
		return TRUE;
	for (; *groups; groups++)
	{
		/* (a Custom Edition map's gbxmodels are the game's models) */
		if (tag_validate_globals.custom_edition && instance->group_tag == GBXMODEL_GROUP_TAG && *groups == MODEL_GROUP_TAG)
			return TRUE;
		if (instance->group_tag == *groups ||
			instance->parent_group_tags[0] == *groups ||
			instance->parent_group_tags[1] == *groups)
		{
			return TRUE;
		}
	}

	return FALSE;
}

static char const *groups_text(
	unsigned long const *groups,
	char *text,
	size_t size)
{
	char group[5];

	text[0] = 0;
	if (!groups)
		return "any";
	for (; *groups && strlen(text) + 6 < size; groups++)
	{
		if (text[0])
			strcat(text, ",");
		strcat(text, tag_to_text(*groups, group));
	}

	return text;
}

static long integer_get(
	byte const *address,
	short size,
	boolean is_unsigned)
{
	switch (size)
	{
	case 1:
		return is_unsigned ? (long)*address : (long)*(signed char const *)address;
	case 2:
		return is_unsigned ? (long)*(unsigned short const *)address : (long)*(short const *)address;
	default:
		return *(long const *)address;
	}
}

static void integer_set(
	byte *address,
	short size,
	long value)
{
	switch (size)
	{
	case 1:
		*address = (byte)value;
		break;
	case 2:
		*(short *)address = (short)value;
		break;
	default:
		*(long *)address = value;
		break;
	}
}

/* NONE in an integer of size bytes, as it reads (an unsigned byte's NONE is
0xFF) */
static long integer_none(
	short size,
	boolean is_unsigned)
{
	if (!is_unsigned)
		return NONE;

	return size == 1 ? 0xFF : size == 2 ? 0xFFFF : NONE;
}

/* the block a block index indexes */
static struct tag_block const *block_index_target(
	struct tag_validation *validation,
	struct tag_schema_field const *field)
{
	byte *base;

	if (field->target_level == TAG_SCHEMA_ROOT)
		base = validation->frames[0].base;
	else if (field->target_level == TAG_SCHEMA_STRUCTURE)
		base = validation->structure;
	else if (field->target_level >= 0 && field->target_level < validation->depth)
		base = validation->frames[validation->depth - 1 - field->target_level].base;
	else
		return NULL;

	return (struct tag_block const *)(base + field->target_offset);
}

static void validate_block_extent(
	struct tag_validation *validation,
	struct tag_block *block,
	struct tag_schema_field const *field)
{
	struct tag_schema_definition const *definition = field->definition;

	VALIDATE_MOVE(block->address);
	if (!tag_validate_globals.kept_definition_count || !definition_kept(&block->definition))
		block->definition = XBOX_NULL;
	/* port: a Custom Edition or Halo PC map's block of fewer than no
	elements (HaloMD's mgmsuper_1: the grenade smoke effect's events, -1),
	which Halo PC, counting up to it, took for none: none */
	if (block->count < 0 && tag_validate_globals.custom_edition)
	{
		tag_validate_correct(validation, "has %ld elements: none", block->count);
		block->count = 0;
	}
	if (block->count < 0)
	{
		tag_validate_refuse(validation, "has %ld elements", block->count);
		return;
	}
	/* port: a Custom Edition or Halo PC map's block with elements and no
	address (HaloMD's mgmsuper_1: a grenade smoke effect's 32 locations),
	which Halo PC tolerated while nothing read it: none, its indices then
	corrected as any past a block's count */
	if (block->count && !block->address && tag_validate_globals.custom_edition)
	{
		tag_validate_correct(validation, "has %ld elements at 00000000: none", block->count);
		block->count = 0;
	}
	if (field->maximum > 0 && block->count > field->maximum &&
		!(tag_validate_globals.custom_edition && TEST_FLAG(field->flags, _tag_schema_tool_maximum_bit)) &&
		!(tag_validate_globals.local_placements && TEST_FLAG(field->flags, _tag_schema_local_placement_bit) &&
			block->count <= SHORT_MAX))
	{
		tag_validate_correct(validation, "has %ld elements, more than the game's %ld: cut to %ld",
			block->count, field->maximum, field->maximum);
		block->count = field->maximum;
	}
	if (block->count &&
		((unsigned long)block->count > validation->region_size / (unsigned long)definition->size ||
			!region_contains(validation, xbox_pointer(block->address), (unsigned long)block->count * definition->size)))
	{
		tag_validate_refuse(validation, "has %ld elements of %ld bytes at %08lx, outside the tags",
			block->count, definition->size, (unsigned long)block->address);
		return;
	}
	if (!claim_trailing_definition(validation, block, definition) &&
		!claim_extent(xbox_pointer(block->address), (unsigned long)block->count * definition->size, definition))
	{
		tag_validate_refuse(validation, "has %ld elements of %ld bytes at %08lx, which overlap another's%s",
			block->count, definition->size, (unsigned long)block->address,
			extent_find(xbox_pointer(block->address)) ? " (one of other fields or fewer bytes, starting there)" : "");
		return;
	}
	if (!block->count)
		block->address = XBOX_NULL;

	return;
}

static void validate_data_extent(
	struct tag_validation *validation,
	struct tag_data *data,
	struct tag_schema_field const *field)
{
	if (!tag_validate_globals.kept_definition_count || !definition_kept(&data->definition))
		data->definition = XBOX_NULL;
	if (data->size < 0)
	{
		tag_validate_refuse(validation, "has %ld bytes", data->size);
		return;
	}
	if (field->maximum > 0 && data->size > field->maximum)
	{
		tag_validate_correct(validation, "has %ld bytes, more than the game's %ld: cut to %ld",
			data->size, field->maximum, field->maximum);
		data->size = field->maximum;
	}
	if (field->type == _tag_schema_file_data)
	{
		if (!tag_validate_file_contains(validation, data->file_offset, data->size))
		{
			tag_validate_refuse(validation, "has %ld bytes at %08lx, outside the map's files",
				data->size, (unsigned long)data->file_offset);
		}
		return;
	}
	VALIDATE_MOVE(data->address);
	if (data->size && !region_contains(validation, xbox_pointer(data->address), data->size))
	{
		tag_validate_refuse(validation, "has %ld bytes at %08lx, outside the tags",
			data->size, (unsigned long)data->address);
		return;
	}
	/* (data in the tags that runs into another's, as a hand-lengthened
	string can (HaloMD's bgplus_5: a HUD message 6 bytes into the next),
	is the one that came first's: this one is none, rather than the map
	refused; no two may still hold the same bytes) */
	if (data->size && !claim_extent(xbox_pointer(data->address), (unsigned long)data->size, field))
	{
		tag_validate_correct(validation, "has %ld bytes at %08lx, overlapping another's: none",
			data->size, (unsigned long)data->address);
		data->size = 0;
	}
	if (!data->size)
		data->address = XBOX_NULL;

	return;
}

static void validate_tag_index(
	struct tag_validation *validation,
	long *tag_index,
	unsigned long *group_tag,
	unsigned long const *groups)
{
	struct tag_validate_instance *instance;
	struct tag_validate_instance *raw = NULL;
	struct tag_validate_header *header = tag_validate_globals.header;
	short absolute_index = (short)*tag_index;
	char text[96];
	char found[5] = "?";
	char const *why = "no such tag";

	if (*tag_index == NONE)
		return;
	instance = instance_get(*tag_index);
	if (header && absolute_index >= 0 && absolute_index < header->tag_count)
		raw = &HEADER_INSTANCES(header)[absolute_index];
	if (!instance || !instance_in_groups(instance, groups) ||
		(!instance->base_address && instance->group_tag != STRUCTURE_BSP_GROUP_TAG))
	{
		if (raw)
		{
			tag_to_text(raw->group_tag, found);
			why = raw->tag_index != *tag_index ? "handle differs" :
				!instance_in_groups(raw, groups) ? "wrong group" : "no data";
		}
		tag_validate_correct(validation, "names %08lx, not a tag of %s (%s: instance handle %08lx, group '%s'): none",
			*tag_index, groups_text(groups, text, sizeof(text)), why, raw ? raw->tag_index : 0, found);
		*tag_index = NONE;
		return;
	}
	/* (a Custom Edition map's transparent chicago extended shaders are its
	loader's transparent chicago shaders now, cache_file_formats.c: the
	references that say so are not wrong) */
	if (group_tag && tag_validate_globals.custom_edition &&
		*group_tag == TRANSPARENT_CHICAGO_EXTENDED_GROUP_TAG && instance->group_tag == TRANSPARENT_CHICAGO_GROUP_TAG)
	{
		*group_tag = instance->group_tag;
	}
	/* (what the game takes the reference's tag to be: the tag's group) */
	if (group_tag && *group_tag != instance->group_tag)
	{
		char said[5];
		char group[5];

		tag_validate_correct(validation, "says '%s' of a '%s' tag", tag_to_text(*group_tag, said),
			tag_to_text(instance->group_tag, group));
		*group_tag = instance->group_tag;
	}

	return;
}

static void validate_value(
	struct tag_validation *validation,
	byte *address,
	struct tag_schema_field const *field)
{
	boolean is_unsigned = TEST_FLAG(field->flags, _tag_schema_unsigned_bit);
	boolean none_allowed = TEST_FLAG(field->flags, _tag_schema_none_bit);

	switch (field->type)
	{
	case _tag_schema_reference:
	{
		struct tag_reference *reference = (struct tag_reference *)address;

		VALIDATE_MOVE(reference->name);

		/* (a reference to no tag often has a name pointer that is not one,
		in the retail maps too: only one to a tag counts as a correction) */
		if (!string_valid(validation, xbox_pointer(reference->name)))
		{
			if (reference->index != NONE)
				tag_validate_correct(validation, "has a name outside the tags: none");
			reference->name = xbox_address(EMPTY_NAME);
		}
		validate_tag_index(validation, &reference->index, &reference->group_tag, field->definition);
		break;
	}
	case _tag_schema_tag_index:
		validate_tag_index(validation, (long *)address, NULL, field->definition);
		break;
	case _tag_schema_block_index:
	{
		struct tag_block const *target = block_index_target(validation, field);
		long value = integer_get(address, field->size, is_unsigned);
		long none = integer_none(field->size, is_unsigned);
		long count = target ? target->count : 0;

		/* (an empty block's index is none, as below, whether or not it
		may be otherwise) */
		if ((value >= 0 && value < count && value != none) || ((none_allowed || !count) && value == none))
			break;
		tag_validate_correct(validation, "is %ld, past its block's %ld: %s",
			value, count, none_allowed || !count ? "none" : "0");
		integer_set(address, field->size, none_allowed || !count ? NONE : 0);
		break;
	}
	case _tag_schema_enum:
	{
		long value = integer_get(address, field->size, is_unsigned);
		long none = integer_none(field->size, is_unsigned);

		if ((value >= 0 && value < field->maximum && value != none) || (none_allowed && value == none))
			break;
		/* (a Custom Edition map's tools left some shorts big-endian, as tag
		files store them: Hornet's Nest's assault rifle muzzle flash light
		has function types of 256 for 1. The value with its bytes swapped is
		taken when that is one of the field's) */
		if (tag_validate_globals.custom_edition && field->size == 2)
		{
			long swapped = ((value & 0xFF) << 8) | ((value >> 8) & 0xFF);

			if (swapped < field->maximum)
			{
				tag_validate_correct(validation, "is %ld, past its %ld values: %ld, its bytes swapped",
					value, field->maximum, swapped);
				integer_set(address, field->size, swapped);
				break;
			}
		}
		tag_validate_correct(validation, "is %ld, past its %ld values: %s",
			value, field->maximum, none_allowed ? "none" : "0");
		integer_set(address, field->size, none_allowed ? NONE : 0);
		break;
	}
	case _tag_schema_string:
		if (!memchr(address, 0, field->size))
		{
			tag_validate_correct(validation, "is not terminated");
			address[field->size - 1] = 0;
		}
		break;
	case _tag_schema_reset:
		if (field->size <= 4)
			integer_set(address, field->size, field->target_offset);
		else
			memset(address, 0, field->size);
		break;
	}

	return;
}

/* one pass over an element's fields (those of the structures in it too) */
static void validate_fields(
	struct tag_validation *validation,
	byte *base,
	struct tag_schema_definition const *definition)
{
	struct tag_schema_field const *field;
	byte *structure = validation->structure;

	validation->structure = base;
	for (field = definition->fields; field->type != _tag_schema_terminator && !validation->refused; field++)
	{
		short index;

		validation->field_name = field->name;
		for (index = 0; index < field->count && !validation->refused; index++)
		{
			byte *address = base + field->offset + index * field->size;

			switch (field->type)
			{
			case _tag_schema_struct:
				validate_fields(validation, address, field->definition);
				validation->field_name = field->name;
				break;

			case _tag_schema_block:
				if (validation->pass == _pass_extents)
				{
					validate_block_extent(validation, (struct tag_block *)address, field);
				}
				else
				{
					struct tag_block *block = (struct tag_block *)address;
					long element_index;

					/* (the elements, through every pass) */
					for (element_index = 0;
						element_index < block->count && !validation->refused;
						element_index++)
					{
						validate_element(
							validation,
							(byte *)xbox_pointer(block->address) + element_index * ((struct tag_schema_definition const *)field->definition)->size,
							field->definition,
							field->name,
							element_index);
					}
					validation->field_name = field->name;
				}
				break;

			case _tag_schema_data:
			case _tag_schema_file_data:
				if (validation->pass == _pass_extents)
					validate_data_extent(validation, (struct tag_data *)address, field);
				break;

			case _tag_schema_custom_edition_prepare:
			case _tag_schema_check:
				if ((field->type == _tag_schema_check ? validation->pass == _pass_checks :
					tag_validate_globals.custom_edition && validation->pass == _pass_values) &&
					!field->check(validation, base))
				{
					if (!validation->refused)
						tag_validate_refuse(validation, "failed its check");
				}
				break;

			default:
				if (validation->pass == _pass_values)
					validate_value(validation, address, field);
				break;
			}
		}
	}
	validation->structure = structure;

	return;
}

/* an element, and the elements of its blocks: in the first walk, its
extents then its values then its blocks' elements (so that an index's
block is checked before the index); in the checks' walk, its checks then
its blocks' elements */
static void validate_element(
	struct tag_validation *validation,
	byte *base,
	struct tag_schema_definition const *definition,
	char const *field_name,
	long element_index)
{
	struct tag_validation_frame *frame;
	short pass = validation->pass;

	if (validation->depth >= MAXIMUM_VALIDATION_DEPTH)
	{
		tag_validate_refuse(validation, "is too deep");
		return;
	}
	frame = &validation->frames[validation->depth++];
	frame->base = base;
	frame->definition = definition;
	frame->field_name = field_name;
	frame->element_index = element_index;

	if (pass == _pass_checks)
	{
		/* (its checks, then its blocks': validate_fields does both) */
		validate_fields(validation, base, definition);
	}
	else
	{
		validation->pass = _pass_extents;
		validate_fields(validation, base, definition);
		if (!validation->refused)
		{
			validation->pass = _pass_values;
			validate_fields(validation, base, definition);
		}
		validation->pass = pass;
	}
	validation->depth--;

	return;
}

/* the blocks' elements are walked in the values pass (validate_fields); the
first walk starts each tag there */
static void validate_tag(
	struct tag_validation *validation,
	long tag_index,
	void *root,
	struct tag_schema_definition const *definition,
	short pass)
{
	validation->tag_index = tag_index;
	validation->depth = 0;
	validation->structure = root;
	validation->field_name = NULL;
	validation->pass = pass;
	validate_element(validation, root, definition, NULL, NONE);

	return;
}

/* whether a definition's fields (and those of the structures in it) all
lie within it, as the walk assumes: a field past its definition's size
would be read and written in bytes that another tag may hold. A mistake
in a schema, reported (once) and the map refused, never trusted */
static boolean definition_fits(
	struct tag_schema_definition const *definition,
	short depth)
{
	struct tag_schema_field const *field;

	if (depth > MAXIMUM_VALIDATION_DEPTH)
		return FALSE;
	for (field = definition->fields; field->type != _tag_schema_terminator; field++)
	{
		/* (a structure's bytes are its definition's: the last of an array
		ends there) */
		long end = field->type == _tag_schema_struct && field->count >= 1 ?
			field->offset + (long)field->size * (field->count - 1) +
				((struct tag_schema_definition const *)field->definition)->size :
			field->offset + (long)field->size * field->count;

		if (field->type != _tag_schema_check &&
			(field->offset < 0 || field->count < 1 || end > definition->size))
		{
			char message[MAXIMUM_MESSAGE_LENGTH];

			snprintf(message, sizeof(message), "the tag schema '%s' has its field '%s' at %ld..%ld, past its %ld bytes",
				definition->name, field->name, field->offset, end, definition->size);
			tag_validate_report(message);
			return FALSE;
		}
		if ((field->type == _tag_schema_struct || field->type == _tag_schema_block) &&
			!definition_fits(field->definition, depth + 1))
		{
			return FALSE;
		}
		if (field->type == _tag_schema_struct &&
			((struct tag_schema_definition const *)field->definition)->size > field->size)
		{
			char message[MAXIMUM_MESSAGE_LENGTH];

			snprintf(message, sizeof(message), "the tag schema '%s' has its structure '%s' of %ld bytes in %d",
				definition->name, field->name, ((struct tag_schema_definition const *)field->definition)->size,
				field->size);
			tag_validate_report(message);
			return FALSE;
		}
	}

	return TRUE;
}

/* whether every group's schema fits (definition_fits), Custom Edition's
too, found once */
static boolean schemas_fit(
	void)
{
	static short fit = NONE;

	if (fit == NONE)
	{
		struct tag_schema_group const *const *list;
		struct tag_schema_group const *group;

		fit = TRUE;
		for (group = tag_schema_custom_edition_groups; group->group_tag && fit; group++)
		{
			if (group->definition && !definition_fits(group->definition, 0))
				fit = FALSE;
		}
		for (list = tag_schema_group_lists; *list && fit; list++)
		{
			for (group = *list; group->group_tag && fit; group++)
			{
				if (group->definition && !definition_fits(group->definition, 0))
					fit = FALSE;
			}
		}
	}

	return (boolean)fit;
}

/* a tag of the table through a pass of its group's schema, if it has one */
static void validate_instance(
	struct tag_validation *validation,
	struct tag_validate_instance *instance,
	short pass)
{
	struct tag_schema_group const *group = schema_group_get(instance->group_tag);

	if (group && group->definition && instance->base_address)
		validate_tag(validation, instance->tag_index, xbox_pointer(instance->base_address), group->definition, pass);

	return;
}

static void validation_new(
	struct tag_validation *validation,
	void *region,
	unsigned long region_size)
{
	memset(validation, 0, sizeof(*validation));
	validation->region = region;
	validation->region_size = region_size;
	validation->tag_index = NONE;

	return;
}

/* a header's vertex and index buffers: in the region and claimed, their
data in the region */
static boolean validate_buffers(
	struct tag_validation *validation,
	byte *vertex_buffers,
	long vertex_buffer_count,
	byte *index_buffers,
	long index_buffer_count)
{
	long index;

	validation->vertex_buffers = vertex_buffers;
	validation->vertex_buffer_count = vertex_buffer_count;
	validation->index_buffers = index_buffers;
	validation->index_buffer_count = index_buffer_count;
	if (vertex_buffer_count < 0 || index_buffer_count < 0 ||
		(unsigned long)vertex_buffer_count > validation->region_size / BUFFER_SIZE ||
		(unsigned long)index_buffer_count > validation->region_size / BUFFER_SIZE ||
		(vertex_buffer_count && !region_contains(validation, vertex_buffers, vertex_buffer_count * BUFFER_SIZE)) ||
		(index_buffer_count && !region_contains(validation, index_buffers, index_buffer_count * BUFFER_SIZE)) ||
		!claim(vertex_buffers, vertex_buffer_count * BUFFER_SIZE) ||
		!claim(index_buffers, index_buffer_count * BUFFER_SIZE))
	{
		tag_validate_refuse(validation, "has its vertex or index buffers outside the tags");
		return FALSE;
	}
	for (index = 0; index < vertex_buffer_count + index_buffer_count; index++)
	{
		byte *buffer = index < vertex_buffer_count ?
			vertex_buffers + index * BUFFER_SIZE :
			index_buffers + (index - vertex_buffer_count) * BUFFER_SIZE;
		/* (the buffer's Data, its bytes' address before it is registered) */
		void *data;

		VALIDATE_MOVE(*(void **)(buffer + 4));
		data = xbox_pointer(*(XPTR(void) *)(buffer + 4));

		if (!region_contains(validation, data, 1))
		{
			tag_validate_refuse(validation, "has a vertex or index buffer's data at %08lx, outside the tags",
				(unsigned long)POINTER_BITS(data));
			return FALSE;
		}
	}

	return TRUE;
}

/* ---------- groups inferred from references (map protection) */

enum
{
	MAXIMUM_INFERENCE_ELEMENTS = 2000000
};

struct inference_context
{
	byte *buffer;
	unsigned long address;
	unsigned long size;
};

static byte tag_validate_walked[UNSIGNED_SHORT_MAX + 1];

/* the bytes at a runtime address, if size bytes of them lie in the context */
static byte *inference_translate(
	struct inference_context const *context,
	unsigned long address,
	unsigned long size)
{
	unsigned long offset = address - context->address;

	if (address < context->address || offset > context->size || size > context->size - offset)
		return NULL;

	return context->buffer + offset;
}

static boolean group_accepted(
	unsigned long group_tag,
	unsigned long const *groups)
{
	struct tag_schema_group const *group = schema_group_get(group_tag);

	if (!groups)
		return TRUE;
	for (; *groups; groups++)
	{
		if (*groups == group_tag ||
			(group && (group->parent_group_tags[0] == *groups || group->parent_group_tags[1] == *groups)) ||
			(tag_validate_globals.custom_edition && group_tag == GBXMODEL_GROUP_TAG && *groups == MODEL_GROUP_TAG))
		{
			return TRUE;
		}
	}

	return FALSE;
}

static struct
{
	long budget;
	long regrouped;
} tag_validate_inference;
enum
{
	MAXIMUM_PENDING_BSP_GROUPS = 4096
};

/* the groups a structure bsp's references give tags, noted as the bsp is
read and applied with the rest (tag_validate_custom_edition_infer_groups):
the tags' own table must not change before the map's checksum is taken */
static struct
{
	long count;
	long tag_index[MAXIMUM_PENDING_BSP_GROUPS];
	unsigned long group_tag[MAXIMUM_PENDING_BSP_GROUPS];
} tag_validate_pending_groups;

static boolean tag_validate_inference_defer = FALSE;

static void pending_group_add(
	long tag_index,
	unsigned long group_tag)
{
	long index;

	for (index = 0; index < tag_validate_pending_groups.count; index++)
	{
		if (tag_validate_pending_groups.tag_index[index] == tag_index)
			return;
	}
	if (tag_validate_pending_groups.count < MAXIMUM_PENDING_BSP_GROUPS)
	{
		tag_validate_pending_groups.tag_index[tag_validate_pending_groups.count] = tag_index;
		tag_validate_pending_groups.group_tag[tag_validate_pending_groups.count] = group_tag;
		tag_validate_pending_groups.count++;
	}

	return;
}
static void infer_reference(
	struct tag_reference const *reference,
	unsigned long const *groups)
{
	struct tag_validate_header *header = tag_validate_globals.header;
	short absolute_index = (short)reference->index;
	struct tag_validate_instance *instance;
	struct tag_schema_group const *group;

	if (reference->index == NONE || absolute_index < 0 || absolute_index >= header->tag_count)
		return;
	instance = &HEADER_INSTANCES(header)[absolute_index];
	group = schema_group_get(reference->group_tag);
	if (instance->tag_index != reference->index || schema_group_get(instance->group_tag) ||
		!group || !group_accepted(reference->group_tag, groups))
	{
		return;
	}
	if (tag_validate_inference_defer)
	{
		pending_group_add(reference->index, reference->group_tag);
		return;
	}
	instance->group_tag = reference->group_tag;
	instance->parent_group_tags[0] = group->parent_group_tags[0];
	instance->parent_group_tags[1] = group->parent_group_tags[1];
	tag_validate_inference.regrouped++;

	return;
}

static void infer_walk(
	struct inference_context const *context,
	byte *base,
	struct tag_schema_definition const *definition,
	short depth)
{
	struct tag_schema_field const *field;

	if (depth >= MAXIMUM_VALIDATION_DEPTH)
		return;
	for (field = definition->fields; field->type != _tag_schema_terminator; field++)
	{
		short index;

		for (index = 0; index < field->count && tag_validate_inference.budget > 0; index++)
		{
			byte *address = base + field->offset + index * field->size;

			if (field->type == _tag_schema_struct)
			{
				infer_walk(context, address, field->definition, depth);
			}
			else if (field->type == _tag_schema_reference)
			{
				infer_reference((struct tag_reference const *)address, field->definition);
			}
			else if (field->type == _tag_schema_block)
			{
				struct tag_block const *block = (struct tag_block const *)address;
				struct tag_schema_definition const *element_definition = field->definition;
				byte *elements;
				long element_index;

				if (block->count <= 0 || element_definition->size <= 0 ||
					(unsigned long)block->count > context->size / (unsigned long)element_definition->size)
				{
					continue;
				}
				elements = inference_translate(context, (unsigned long)block->address,
					(unsigned long)block->count * element_definition->size);
				for (element_index = 0; elements && element_index < block->count && tag_validate_inference.budget-- > 0;
					element_index++)
				{
					infer_walk(context, elements + element_index * element_definition->size,
						element_definition, depth + 1);
				}
			}
		}
	}

	return;
}

/* A protected map's tags have their groups scrambled in the tag table
(the extractors' "INVALID"), while the references to them keep the real
ones, which is all Halo PC read. Every tag of a known group is walked once,
and each tag it refers to that has no known group is given the group the
reference says; the tags that gives a group are walked in turn. Returns how
many were given one. Call it on the loaded tags before they are converted
or validated. */
long tag_validate_custom_edition_infer_groups(
	void *tag_header,
	long loaded_size,
	unsigned long tag_cache_size,
	char const *map_name)
{
	struct tag_validate_custom_edition_header *header = tag_header;
	struct tag_validation validation;
	struct inference_context context;
	long pending_index;
	long absolute_index;
	boolean walked_any;

	validation_begin(&validation, tag_header, loaded_size, tag_cache_size, TRUE, map_name);
	if (!schemas_fit() || tag_cache_size > TAG_VALIDATE_MAXIMUM_TAG_CACHE_SIZE ||
		loaded_size < (long)sizeof(*header) || (unsigned long)loaded_size > tag_cache_size ||
		header->signature != TAG_HEADER_SIGNATURE ||
		header->tag_count <= 0 || header->tag_count > UNSIGNED_SHORT_MAX ||
		!region_contains(&validation, HEADER_INSTANCES(header), header->tag_count * sizeof(struct tag_validate_instance)))
	{
		tag_validate_pending_groups.count = 0;
		return 0;
	}
	context.buffer = tag_header;
	context.address = (unsigned long)xbox_address(tag_header);
	context.size = (unsigned long)loaded_size;
	memset(tag_validate_walked, 0, sizeof(tag_validate_walked));
	memset(&tag_validate_inference, 0, sizeof(tag_validate_inference));
	tag_validate_inference.budget = MAXIMUM_INFERENCE_ELEMENTS;

	for (pending_index = 0; pending_index < tag_validate_pending_groups.count; pending_index++)
	{
		long handle = tag_validate_pending_groups.tag_index[pending_index];
		short absolute = (short)handle;
		struct tag_schema_group const *pending_group =
			schema_group_get(tag_validate_pending_groups.group_tag[pending_index]);
		struct tag_validate_instance *pending_instance;

		if (absolute < 0 || absolute >= header->tag_count || !pending_group)
			continue;
		pending_instance = &HEADER_INSTANCES(header)[absolute];
		if (pending_instance->tag_index != handle || schema_group_get(pending_instance->group_tag))
			continue;
		pending_instance->group_tag = tag_validate_pending_groups.group_tag[pending_index];
		pending_instance->parent_group_tags[0] = pending_group->parent_group_tags[0];
		pending_instance->parent_group_tags[1] = pending_group->parent_group_tags[1];
		tag_validate_inference.regrouped++;
	}
	tag_validate_pending_groups.count = 0;
	do
	{
		walked_any = FALSE;
		for (absolute_index = 0; absolute_index < header->tag_count; absolute_index++)
		{
			struct tag_validate_instance *instance = &HEADER_INSTANCES(header)[absolute_index];
			struct tag_schema_group const *group = schema_group_get(instance->group_tag);

			if (tag_validate_walked[absolute_index] || !group || !group->definition || !instance->base_address ||
				instance->group_tag == STRUCTURE_BSP_GROUP_TAG ||
				!inference_translate(&context, (unsigned long)instance->base_address, group->definition->size))
			{
				continue;
			}
			tag_validate_walked[absolute_index] = TRUE;
			walked_any = TRUE;
			infer_walk(&context, inference_translate(&context, (unsigned long)instance->base_address, group->definition->size),
				group->definition, 0);
		}
	}
	while (walked_any && tag_validate_inference.budget > 0);
	return tag_validate_inference.regrouped;
}

/* A structure bsp's references, as tag_validate_custom_edition_infer_groups
reads the tags': `bsp` is a copy of the bsp's bytes that loads at
bsp_address, in a map whose tag table is at tag_header (tag_data_bytes of
it). The groups they name are noted, and given to the tags when the tags'
own are (the bsp is not in memory yet). */
void tag_validate_custom_edition_note_structure_bsp(
	void *tag_header,
	unsigned long tag_data_bytes,
	long bsp_index,
	void *bsp,
	unsigned long bsp_bytes,
	unsigned long bsp_address,
	char const *map_name)
{
	struct tag_validate_custom_edition_header *header = tag_header;
	struct tag_validation validation;
	struct inference_context context;
	struct tag_schema_group const *group;
	unsigned long root_address;
	byte *root;

	if (bsp_index == 0)
		tag_validate_pending_groups.count = 0;
	tag_validate_claims_make();
	memset(&tag_validate_globals, 0, sizeof(tag_validate_globals));
	tag_validate_globals.header = tag_header;
	tag_validate_globals.tag_data_size = (long)tag_data_bytes;
	tag_validate_globals.tag_cache_size = TAG_VALIDATE_MAXIMUM_TAG_CACHE_SIZE;
	tag_validate_globals.custom_edition = TRUE;
	snprintf(tag_validate_globals.map_name, sizeof(tag_validate_globals.map_name), "%s", map_name);
	validation_new(&validation, tag_header, tag_data_bytes);
	group = schema_group_get(STRUCTURE_BSP_GROUP_TAG);
	if (!schemas_fit() || !group || !group->definition ||
		tag_data_bytes < sizeof(*header) || header->signature != TAG_HEADER_SIGNATURE ||
		header->tag_count <= 0 || header->tag_count > UNSIGNED_SHORT_MAX ||
		!region_contains(&validation, HEADER_INSTANCES(header), header->tag_count * sizeof(struct tag_validate_instance)) ||
		bsp_bytes < sizeof(unsigned long))
	{
		return;
	}
	context.buffer = bsp;
	context.address = bsp_address;
	context.size = bsp_bytes;
	root_address = *(unsigned long const *)bsp;
	root = inference_translate(&context, root_address, group->definition->size);
	if (!root)
		return;
	memset(&tag_validate_inference, 0, sizeof(tag_validate_inference));
	tag_validate_inference.budget = MAXIMUM_INFERENCE_ELEMENTS;
	tag_validate_inference_defer = TRUE;
	infer_walk(&context, root, group->definition, 0);
	tag_validate_inference_defer = FALSE;

	return;
}

/* ---------- public code */

/* the tags at tag_header (tag_data_size bytes of a tag cache), whose header
the caller has checked and claimed: each tag's table entry, then every tag
through its schema, then every tag's checks */
/* port: an earlier tag of another group whose data is at the same address
(a Custom Edition or Halo PC map's tool aliased one tag onto another's
data), or NULL */
static struct tag_validate_instance *instance_sharing_data(
	struct tag_validate_instance *instances,
	long absolute_index)
{
	long other;

	for (other = 0; other < absolute_index; other++)
	{
		if (instances[other].base_address == instances[absolute_index].base_address &&
			instances[other].group_tag != instances[absolute_index].group_tag &&
			instances[other].group_tag != STRUCTURE_BSP_GROUP_TAG)
		{
			return &instances[other];
		}
	}

	return NULL;
}

/* port: whether an earlier tag of the same group has its data at the same
address: a map's tool swapped one tag for another by pointing its entry at
the other's data (Extincion_v3M's spectre is its gauss warthog, and five of
its weapons are others), which Halo PC reads as each tag's own */
static boolean instance_repeats_data(
	struct tag_validate_instance const *instances,
	long absolute_index)
{
	long other;

	for (other = 0; other < absolute_index; other++)
	{
		if (instances[other].base_address == instances[absolute_index].base_address &&
			instances[other].group_tag == instances[absolute_index].group_tag)
		{
			return TRUE;
		}
	}

	return FALSE;
}

/* port: how many bytes there are from address to the next tag's data, or 0
when no tag's data follows it */
static unsigned long instance_room(
	struct tag_validate_instance const *instances,
	long tag_count,
	void const *address)
{
	unsigned long nearest = 0;
	long index;

	for (index = 0; index < tag_count; index++)
	{
		XPTR(void) moved = instances[index].base_address;
		byte const *next;

		/* (the ones after this tag are not moved yet: tag_validate.c's window) */
		VALIDATE_MOVE(moved);
		next = (byte const *)xbox_pointer(moved);
		if (next > (byte const *)address && (!nearest || (unsigned long)(next - (byte const *)address) < nearest))
			nearest = (unsigned long)(next - (byte const *)address);
	}

	return nearest;
}

static boolean validate_tag_table(
	struct tag_validation *validation,
	struct tag_validate_instance *instances,
	long tag_count)
{
	long absolute_index;

	/* the tag table: each tag's index, name, groups and root */
	for (absolute_index = 0; absolute_index < tag_count && !validation->refused; absolute_index++)
	{
		struct tag_validate_instance *instance = &instances[absolute_index];
		struct tag_schema_group const *group = schema_group_get(instance->group_tag);
		unsigned long parent_group_tags[2];

		VALIDATE_MOVE(instance->name);
		VALIDATE_MOVE(instance->base_address);
		validation->tag_index = instance->tag_index;
		if ((short)instance->tag_index != absolute_index)
		{
			tag_validate_refuse(validation, "has tag %08lx in the table's place %ld", instance->tag_index,
				absolute_index);
			break;
		}
		if (!string_valid(validation, xbox_pointer(instance->name)))
		{
			instance->name = xbox_address(EMPTY_NAME);
			tag_validate_correct(validation, "has no name");
		}
		/* (a group's parents are what the game asks a tag's group by
		(tag_get): they are the group's, not the map's) */
		parent_group_tags[0] = group ? group->parent_group_tags[0] : NONE;
		parent_group_tags[1] = group ? group->parent_group_tags[1] : NONE;
		if (instance->parent_group_tags[0] != parent_group_tags[0] ||
			instance->parent_group_tags[1] != parent_group_tags[1])
		{
			char text[5];

			tag_validate_correct(validation, "has the wrong parent groups for '%s'",
				tag_to_text(instance->group_tag, text));
			instance->parent_group_tags[0] = parent_group_tags[0];
			instance->parent_group_tags[1] = parent_group_tags[1];
		}
		/* (a structure bsp's root is where it loads, set as it does) */
		if (instance->group_tag == STRUCTURE_BSP_GROUP_TAG)
		{
			instance->base_address = XBOX_NULL;
			continue;
		}
		if (!instance->base_address)
		{
			/* port: a protected map's tag without data: left empty, and nothing
			may refer to it (validate_tag_index) */
			tag_validate_correct(validation, "has no data");
			continue;
		}
		if (group && group->definition &&
			(!region_contains(validation, xbox_pointer(instance->base_address), group->definition->size) ||
				!claim(xbox_pointer(instance->base_address), group->definition->size)))
		{
			/* port: a Custom Edition or Halo PC map's two tags of other groups at
			one address (HaloMD's sphere_1: the stock generic sound environment
			aliased onto its wind's 64 bytes, the last of its tag data): the one
			whose structure fits in the bytes up to the next tag's keeps them,
			else the smaller; the other has no data, and what refers to it none
			(validate_tag_index). (A failed claim here stopped at its first byte,
			the other's.) */
			struct tag_validate_instance *shared;
			struct tag_schema_group const *shared_group;

			/* (two of one group are read as each tag's own: all of the root was
			claimed by the first, and is walked again as this tag's, as shared
			blocks are, claim_extent) */
			if (tag_validate_globals.custom_edition &&
				region_contains(validation, xbox_pointer(instance->base_address), group->definition->size) &&
				instance_repeats_data(instances, absolute_index))
			{
				tag_validate_globals.shared_extents++;
				continue;
			}
			shared = tag_validate_globals.custom_edition &&
				region_contains(validation, xbox_pointer(instance->base_address), group->definition->size) ?
				instance_sharing_data(instances, absolute_index) : NULL;
			shared_group = shared ? schema_group_get(shared->group_tag) : NULL;

			if (shared_group && shared_group->definition)
			{
				unsigned long size = (unsigned long)group->definition->size;
				unsigned long shared_size = (unsigned long)shared_group->definition->size;
				unsigned long room = instance_room(instances, tag_count, xbox_pointer(instance->base_address));
				boolean fits = room && size <= room;
				boolean shared_fits = room && shared_size <= room;
				boolean keep_this = fits != shared_fits ? fits : size < shared_size;
				char text[5];

				if (!keep_this)
				{
					tag_validate_correct(validation, "has its data where tag %08lx ('%s') has its own: none",
						shared->tag_index, tag_to_text(shared->group_tag, text));
					instance->base_address = XBOX_NULL;
					continue;
				}
				/* (the bytes are this tag's: the other's claim stands for them, what
				it claimed past them is let go, and what this one needs past it is
				claimed) */
				if (shared_size > size)
					unclaim((unsigned long)((byte *)xbox_pointer(instance->base_address) + size - (byte *)tag_validate_globals.header),
						shared_size - size);
				if (size > shared_size && !claim((byte *)xbox_pointer(instance->base_address) + shared_size, size - shared_size))
				{
					tag_validate_refuse(validation, "has its data at %08lx, outside the tags or overlapping another's",
						(unsigned long)instance->base_address);
					break;
				}
				tag_validate_correct(validation, "has the data of tag %08lx ('%s'), which has none now",
					shared->tag_index, tag_to_text(shared->group_tag, text));
				shared->base_address = XBOX_NULL;
				continue;
			}
			if (tag_validate_globals.custom_edition)
				tag_validate_globals.refused_group = instance->group_tag;
			tag_validate_refuse(validation, "has its data at %08lx, outside the tags or overlapping another's",
				(unsigned long)instance->base_address);
			break;
		}
	}

	/* every tag through its schema, then every tag's checks */
	for (absolute_index = 0; absolute_index < tag_count && !validation->refused; absolute_index++)
		validate_instance(validation, &instances[absolute_index], _pass_values);
	for (absolute_index = 0; absolute_index < tag_count && !validation->refused; absolute_index++)
		validate_instance(validation, &instances[absolute_index], _pass_checks);

	/* each tag's name, now that every root, block and data is claimed: a
	name in any of their bytes could lose its terminator to what is written
	there (the corrections above, the game's runtime values), and is none.
	(Tags may share a name: names are only read) */
	for (absolute_index = 0; absolute_index < tag_count && !validation->refused; absolute_index++)
	{
		struct tag_validate_instance *instance = &instances[absolute_index];

		if (xbox_pointer(instance->name) == EMPTY_NAME)
			continue;
		validation->tag_index = instance->tag_index;
		validation->depth = 0;
		validation->field_name = NULL;
		if (!string_valid(validation, xbox_pointer(instance->name)) ||
			tag_validate_any_claimed(xbox_pointer(instance->name), (unsigned long)strlen(xbox_pointer(instance->name)) + 1))
		{
			instance->name = xbox_address(EMPTY_NAME);
			tag_validate_correct(validation, "has its name in a tag's data: none");
		}
	}

	tag_validate_globals.corrections = validation->corrections;
	if (tag_validate_globals.shared_extents && !validation->refused)
	{
		char message[MAXIMUM_MESSAGE_LENGTH];

		snprintf(message, sizeof(message), "the map '%s' has %ld tags, blocks and data that tags share, read as each tag's",
			tag_validate_globals.map_name, tag_validate_globals.shared_extents);
		tag_validate_report(message);
	}

	return !validation->refused;
}

/* the globals for checking tags in a tag cache of tag_cache_size bytes, and
the validation of the tag_data_size bytes at tag_header */
static void validation_begin(
	struct tag_validation *validation,
	void *tag_header,
	long tag_data_size,
	unsigned long tag_cache_size,
	boolean custom_edition,
	char const *map_name)
{
	tag_validate_claims_make();
	memset(&tag_validate_globals, 0, sizeof(tag_validate_globals));
	tag_validate_globals.header = tag_header;
	tag_validate_globals.tag_data_size = tag_data_size;
	tag_validate_globals.tag_cache_size = tag_cache_size;
	tag_validate_globals.custom_edition = custom_edition;
	snprintf(tag_validate_globals.map_name, sizeof(tag_validate_globals.map_name), "%s", map_name);
	memset(tag_validate_claims, 0, CLAIM_WORDS * sizeof(unsigned long));
	extents_clear();
	validation_new(validation, tag_header, (unsigned long)tag_data_size);

	return;
}

boolean tag_validate_tags(
	void *tag_header,
	long tag_data_size,
	long file_length,
	char const *map_name)
{
	struct tag_validate_header *header = tag_header;
	struct tag_validation validation;

	validation_begin(&validation, tag_header, tag_data_size, TAG_CACHE_SIZE, FALSE, map_name);
	tag_validate_globals.file_ranges[0].offset = 0;
	tag_validate_globals.file_ranges[0].size = file_length < 0 ? 0 : (unsigned long)file_length;
	tag_validate_globals.file_range_count = 1;

	if (!schemas_fit())
	{
		tag_validate_refuse(&validation, "cannot be checked: a tag schema is wrong");
		return FALSE;
	}
	VALIDATE_MOVE(header->instances);
	VALIDATE_MOVE(header->vertex_buffers);
	VALIDATE_MOVE(header->index_buffers);
	if (tag_data_size < (long)sizeof(*header) || tag_data_size > TAG_CACHE_SIZE ||
		header->signature != TAG_HEADER_SIGNATURE ||
		header->tag_count <= 0 || header->tag_count > UNSIGNED_SHORT_MAX ||
		!region_contains(&validation, HEADER_INSTANCES(header), header->tag_count * sizeof(struct tag_validate_instance)))
	{
		tag_validate_refuse(&validation, "has a damaged tag header");
		return FALSE;
	}
	if (!claim(header, sizeof(*header)) ||
		!claim(HEADER_INSTANCES(header), header->tag_count * sizeof(struct tag_validate_instance)) ||
		!validate_buffers(&validation, xbox_pointer(header->vertex_buffers), header->vertex_buffer_count,
			xbox_pointer(header->index_buffers), header->index_buffer_count))
	{
		if (!validation.refused)
			tag_validate_refuse(&validation, "has a damaged tag header");
		return FALSE;
	}

	return validate_tag_table(&validation, HEADER_INSTANCES(header), header->tag_count);
}

boolean tag_validate_custom_edition_tags(
	void *tag_header,
	long loaded_size,
	unsigned long tag_cache_size,
	struct tag_validate_file_range const *file_ranges,
	short file_range_count,
	boolean local,
	char const *map_name)
{
	struct tag_validate_custom_edition_header *header = tag_header;
	struct tag_validation validation;
	short range_index;

	validation_begin(&validation, tag_header, loaded_size, tag_cache_size, TRUE, map_name);
	tag_validate_globals.local_placements = local;
	for (range_index = 0; range_index < file_range_count && range_index < MAXIMUM_TAG_VALIDATE_FILE_RANGES; range_index++)
		tag_validate_globals.file_ranges[range_index] = file_ranges[range_index];
	tag_validate_globals.file_range_count = range_index;

	if (!schemas_fit())
	{
		tag_validate_refuse(&validation, "cannot be checked: a tag schema is wrong");
		return FALSE;
	}
	/* (where the tag cache is not at 0x40440000, its addresses move as the
	window's do: halo_port_window.h) */
	VALIDATE_MOVE(header->instances);
	if (tag_cache_size > TAG_VALIDATE_MAXIMUM_TAG_CACHE_SIZE ||
		loaded_size < (long)sizeof(*header) || (unsigned long)loaded_size > tag_cache_size ||
		header->signature != TAG_HEADER_SIGNATURE ||
		header->tag_count <= 0 || header->tag_count > UNSIGNED_SHORT_MAX ||
		!region_contains(&validation, HEADER_INSTANCES(header), header->tag_count * sizeof(struct tag_validate_instance)) ||
		!claim(header, sizeof(*header)) ||
		!claim(HEADER_INSTANCES(header), header->tag_count * sizeof(struct tag_validate_instance)))
	{
		tag_validate_refuse(&validation, "has a damaged tag header");
		return FALSE;
	}
	/* (no buffers: its models and bsps are given theirs as they are made
	this build's, custom_edition_geometry.c) */
	validate_buffers(&validation, NULL, 0, NULL, 0);

	return validate_tag_table(&validation, HEADER_INSTANCES(header), header->tag_count);
}

boolean tag_validate_structure_bsp(
	long tag_index,
	void *base,
	long size)
{
	struct tag_validate_header *header = tag_validate_globals.header;
	struct tag_validate_structure_bsp_header *bsp_header = base;
	struct tag_validate_instance *instance = instance_get(tag_index);
	struct tag_schema_group const *group = schema_group_get(STRUCTURE_BSP_GROUP_TAG);
	struct tag_validation validation;
	unsigned long tag_cache_offset = (unsigned long)((byte *)base - (byte *)header);

	validation_new(&validation, base, (unsigned long)size);
	validation.tag_index = tag_index;
	if (!header || !instance || instance->group_tag != STRUCTURE_BSP_GROUP_TAG ||
		size < (long)sizeof(*bsp_header) ||
		tag_cache_offset < (unsigned long)tag_validate_globals.tag_data_size ||
		tag_cache_offset > tag_validate_globals.tag_cache_size ||
		(unsigned long)size > tag_validate_globals.tag_cache_size - tag_cache_offset)
	{
		tag_validate_refuse(&validation, "has a structure bsp outside the tag cache");
		return FALSE;
	}
	/* (another bsp may have been where this one is) */
	unclaim(tag_validate_globals.tag_data_size, tag_validate_globals.tag_cache_size - tag_validate_globals.tag_data_size);
	extents_forget_from((unsigned long)tag_validate_globals.tag_data_size);
	VALIDATE_MOVE(bsp_header->base_address);
	VALIDATE_MOVE(bsp_header->vertex_buffers);
	VALIDATE_MOVE(bsp_header->index_buffers);

	if (bsp_header->signature != STRUCTURE_BSP_HEADER_SIGNATURE ||
		!claim(bsp_header, sizeof(*bsp_header)) ||
		!validate_buffers(&validation, xbox_pointer(bsp_header->vertex_buffers), bsp_header->vertex_buffer_count,
			xbox_pointer(bsp_header->index_buffers), bsp_header->index_buffer_count))
	{
		if (!validation.refused)
			tag_validate_refuse(&validation, "has a damaged structure bsp header");
		return FALSE;
	}
	if (group && group->definition)
	{
		if (!region_contains(&validation, xbox_pointer(bsp_header->base_address), group->definition->size) ||
			!claim(xbox_pointer(bsp_header->base_address), group->definition->size))
		{
			tag_validate_refuse(&validation, "has its structure bsp at %08lx, outside it",
				(unsigned long)bsp_header->base_address);
			return FALSE;
		}
		validate_tag(&validation, tag_index, xbox_pointer(bsp_header->base_address), group->definition, _pass_values);
		if (!validation.refused)
			validate_tag(&validation, tag_index, xbox_pointer(bsp_header->base_address), group->definition, _pass_checks);
	}
	tag_validate_globals.corrections += validation.corrections;

	return !validation.refused;
}

long tag_validate_refused_group(
	void)
{
	return tag_validate_globals.refused_group;
}

long tag_validate_corrections(
	void)
{
	return tag_validate_globals.corrections;
}

/* (for tools/map_validate.c's fuzzing: which bytes the last validation
found to be a tag's root, block or data) */
boolean tag_validate_claimed(
	void const *address)
{
	unsigned long offset = (unsigned long)(POINTER_BITS(address) - POINTER_BITS(tag_validate_globals.header));

	if (!tag_validate_globals.header || POINTER_BITS(address) < POINTER_BITS(tag_validate_globals.header) ||
		offset >= tag_validate_globals.tag_cache_size)
	{
		return FALSE;
	}

	return (tag_validate_claims[offset / CLAIM_BITS] & (1UL << (offset % CLAIM_BITS))) != 0;
}

/* whether any of the size bytes at address were found to be a tag's root,
block or data (for checks: a buffer's data the game draws from must not be
bytes it writes to as it runs) */
boolean tag_validate_any_claimed(
	void const *address,
	unsigned long size)
{
	unsigned long offset;
	unsigned long bit;

	if (mcc_validation_callbacks)
		return mcc_validation_callbacks->any_claimed(address, size);
	offset = (unsigned long)(POINTER_BITS(address) - POINTER_BITS(tag_validate_globals.header));

	if (!tag_validate_globals.header || POINTER_BITS(address) < POINTER_BITS(tag_validate_globals.header) ||
		offset > tag_validate_globals.tag_cache_size || size > tag_validate_globals.tag_cache_size - offset)
	{
		return TRUE;
	}
	for (bit = offset; bit < offset + size; )
	{
		unsigned long word = tag_validate_claims[bit / CLAIM_BITS];

		if (bit % CLAIM_BITS == 0 && offset + size - bit >= CLAIM_BITS)
		{
			if (word)
				return TRUE;
			bit += CLAIM_BITS;
		}
		else
		{
			if (word & (1UL << (bit % CLAIM_BITS)))
				return TRUE;
			bit++;
		}
	}

	return FALSE;
}

void tag_validate_refuse(
	struct tag_validation *validation,
	char const *format,
	...)
{
	va_list arguments;

	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
	{
		va_start(arguments, format);
		mcc_validation_callbacks->message(validation, TRUE, format, arguments);
		va_end(arguments);
		return;
	}

	if (!validation->refused && tag_validate_globals.custom_edition && validation->depth)
	{
		struct tag_validate_instance *instance = instance_get(validation->tag_index);

		if (instance)
			tag_validate_globals.refused_group = instance->group_tag;
	}
	validation->refused = TRUE;
	va_start(arguments, format);
	validation_message(validation, "cannot be played", format, arguments);
	va_end(arguments);

	return;
}

void tag_validate_non_negative(
	struct tag_validation *validation,
	char const *name,
	real *value)
{
	if (!(*value >= 0.0f))
	{
		tag_validate_correct(validation, "has a %s of %f: 0", name, *value);
		*value = 0.0f;
	}

	return;
}

void tag_validate_correct(
	struct tag_validation *validation,
	char const *format,
	...)
{
	va_list arguments;

	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
	{
		va_start(arguments, format);
		mcc_validation_callbacks->message(validation, FALSE, format, arguments);
		va_end(arguments);
		return;
	}

	validation->corrections++;
	if (validation->corrections <= MAXIMUM_LOGGED_CORRECTIONS)
	{
		va_start(arguments, format);
		validation_message(validation, "is corrected", format, arguments);
		va_end(arguments);
	}
	else if (validation->corrections == MAXIMUM_LOGGED_CORRECTIONS + 1)
	{
		char message[MAXIMUM_MESSAGE_LENGTH];

		snprintf(message, sizeof(message), "the map '%s' has more corrections, not logged",
			tag_validate_globals.map_name);
		tag_validate_report(message);
	}

	return;
}

boolean tag_validate_file_contains(
	struct tag_validation *validation,
	long offset,
	long size)
{
	short range_index;

	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->file_contains(validation, offset, size);


	(void)validation;
	if (offset < 0 || size < 0)
		return FALSE;
	for (range_index = 0; range_index < tag_validate_globals.file_range_count; range_index++)
	{
		struct tag_validate_file_range const *range = &tag_validate_globals.file_ranges[range_index];

		if ((unsigned long)offset >= range->offset && (unsigned long)offset - range->offset <= range->size &&
			(unsigned long)size <= range->size - ((unsigned long)offset - range->offset))
		{
			return TRUE;
		}
	}

	return FALSE;
}

void *tag_validate_root(
	struct tag_validation *validation)
{
	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->root(validation);
	return validation->depth > 0 ? validation->frames[0].base : NULL;
}

boolean tag_validate_custom_edition(
	struct tag_validation *validation)
{
	/* (an MCC map's: laid out as Custom Edition's only when its tags are
	taken out as bundles, mcc_tags_validate_bundle) */
	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->custom_edition ? mcc_validation_callbacks->custom_edition(validation) : FALSE;
	(void)validation;

	return tag_validate_globals.custom_edition;
}

boolean tag_validate_contains(
	struct tag_validation *validation,
	void const *address,
	unsigned long size)
{
	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->contains(validation, address, size);
	return region_contains(validation, address, size);
}

void *tag_validate_tag_get(
	struct tag_validation *validation,
	long tag_index,
	unsigned long group_tag)
{
	struct tag_validate_instance *instance;
	unsigned long groups[2];

	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->tag_get(validation, tag_index, group_tag);
	instance = instance_get(tag_index);

	(void)validation;
	groups[0] = group_tag;
	groups[1] = 0;
	if (!instance || !instance->base_address || !instance_in_groups(instance, groups))
		return NULL;

	return xbox_pointer(instance->base_address);
}

static void *buffer_data(
	byte *buffers,
	long count,
	void const *buffer)
{
	unsigned long offset;

	/* a part's or a BSP's pointer to its buffer is in the map data as it was
	linked, and the header's buffers have been moved with the window
	(validate_buffers): it is moved as the game moves it to draw from it
	(rasterizer_geometry.c's vertex_buffer_hardware_format) */
#ifndef HALO_64BIT
	buffer = PORT_WINDOW_REBASE((void *)buffer);
#endif
	offset = (unsigned long)(POINTER_BITS(buffer) - POINTER_BITS(buffers));

	if (POINTER_BITS(buffer) < POINTER_BITS(buffers) || offset % BUFFER_SIZE ||
		offset / BUFFER_SIZE >= (unsigned long)count)
	{
		return NULL;
	}

	return *(void **)((byte const *)buffer + 4);
}

void *tag_validate_vertex_buffer_data(
	struct tag_validation *validation,
	void const *buffer)
{
	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->buffer_data(validation, buffer, FALSE);
	return buffer_data(validation->vertex_buffers, validation->vertex_buffer_count, buffer);
}

void *tag_validate_index_buffer_data(
	struct tag_validation *validation,
	void const *buffer)
{
	if (mcc_validation_callbacks && mcc_validation_callbacks->owns(validation))
		return mcc_validation_callbacks->buffer_data(validation, buffer, TRUE);
	return buffer_data(validation->index_buffers, validation->index_buffer_count, buffer);
}
