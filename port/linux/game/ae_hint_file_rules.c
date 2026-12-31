/*
AE_HINT_FILE_RULES.C

See ae_hint_file_rules.h.
*/

#include <math.h>
#include <string.h>
#include "ae_hint_file_rules.h"

enum
{
	SYNTAX_HEADER = 0x38, NODE_BYTES = 0x14, NODES_MOST = 32767, DEPTH_MOST = 48, SCRIPTS_MOST = 2048,
	NODE_PRIMITIVE = 1, NODE_SCRIPT = 2, ARGUMENTS_MOST = 8
};

#define NO_NODE 0xFFFFFFFFu

struct block
{
	uint8_t const *at;
	uint32_t count;
};

struct reader
{
	uint8_t const *tags, *nodes, *strings;
	uint32_t bytes, base, node_count, string_bytes;
	struct block names, volumes, scripts, flags;
	uint8_t seen[NODES_MOST / 8 + 1];
	/* the script being read: its guide points, the one now shown (-1 none) */
	struct ae_hint_file_guides *out;
	int open;
};

struct node
{
	uint16_t salt, value, flags;
	uint32_t next, string, data;
};

static uint16_t u16(uint8_t const *p)
{
	return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t u32(uint8_t const *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static float real_of(uint32_t bits)
{
	float value;

	memcpy(&value, &bits, sizeof(value));
	return value;
}

static uint8_t const *inside(struct reader const *reader, uint32_t address, uint64_t size)
{
	uint32_t offset = address - reader->base;

	if (address < reader->base || offset > reader->bytes || size > reader->bytes - offset)
		return NULL;
	return reader->tags + offset;
}

static struct block block_at(struct reader const *reader, uint8_t const *field, uint32_t stride, uint32_t most)
{
	struct block block = { NULL, 0 };
	uint32_t count = u32(field);

	if (count && count <= most)
		block.at = inside(reader, u32(field + 4), (uint64_t)count * stride);
	if (block.at)
		block.count = count;
	return block;
}

static int node_at(struct reader const *reader, uint32_t handle, struct node *node)
{
	uint32_t index = handle & 0xFFFFu;
	uint8_t const *at;

	if (handle == NO_NODE || index >= reader->node_count)
		return 0;
	at = reader->nodes + index * NODE_BYTES;
	node->salt = u16(at);
	node->value = u16(at + 2);
	node->flags = u16(at + 6);
	node->next = u32(at + 8);
	node->string = u32(at + 12);
	node->data = u32(at + 16);
	/* (a handle's salt is the node's own; a bare index has none) */
	return node->salt && (!(handle >> 16) || node->salt == (handle >> 16));
}

/* a node's name in the level's string constants, "" none */
static char const *node_string(struct reader const *reader, struct node const *node)
{
	if (node->string >= reader->string_bytes ||
		!memchr(reader->strings + node->string, 0, reader->string_bytes - node->string))
	{
		return "";
	}
	return (char const *)reader->strings + node->string;
}

/* a call's function name and arguments; 0 when the node is no call */
static char const *call_of(struct reader const *reader, struct node const *node, struct node *arguments, int *count)
{
	struct node name;
	uint32_t next;

	*count = 0;
	if ((node->flags & (NODE_PRIMITIVE | NODE_SCRIPT)) || !node_at(reader, node->data, &name) || !(name.flags & NODE_PRIMITIVE))
		return NULL;
	for (next = name.next; *count < ARGUMENTS_MOST && node_at(reader, next, &arguments[*count]); (*count)++)
		next = arguments[*count].next;
	return node_string(reader, &name);
}

/* (players), (player0): a call of that name, or the level's own script of that name */
static int is_players(struct reader const *reader, struct node const *node)
{
	struct node arguments[ARGUMENTS_MOST];
	char const *name;
	int count;

	if (node->flags & NODE_SCRIPT)
	{
		if (node->value >= reader->scripts.count)
			return 0;
		return !strncmp((char const *)reader->scripts.at + node->value * AE_HINT_SCRIPT_BYTES, "player", 6);
	}
	name = call_of(reader, node, arguments, &count);
	if (!name)
		return 0;
	if (!strncmp(name, "player", 6))
		return 1;
	if ((!strcmp(name, "list_get") || !strcmp(name, "unit")) && count)
	{
		struct node first = arguments[0];

		if (first.flags & NODE_PRIMITIVE)
			return 0;
		if (first.flags & NODE_SCRIPT)
			return is_players(reader, &first);
		name = call_of(reader, &first, arguments, &count);
		return name && !strcmp(name, "players");
	}
	return 0;
}

static struct ae_hint_file_place *place_new(struct reader *reader)
{
	struct ae_hint_file_guide *guide;

	if (reader->open < 0)
		return NULL;
	guide = &reader->out->guides[reader->open];
	if (guide->place_count >= AE_HINT_PLACES_MOST)
		return NULL;
	return &guide->places[guide->place_count];
}

static void volume_place(struct reader *reader, struct node const *arguments, int count)
{
	struct ae_hint_file_place *place = place_new(reader);
	uint8_t const *volume;
	int axis;

	if (!place || count < 2 || !(arguments[0].flags & NODE_PRIMITIVE) || !is_players(reader, &arguments[1]) ||
		(arguments[0].data & 0xFFFFu) >= reader->volumes.count)
	{
		return;
	}
	volume = reader->volumes.at + (arguments[0].data & 0xFFFFu) * AE_HINT_VOLUME_BYTES;
	memset(place, 0, sizeof(*place));
	place->kind = AE_HINT_PLACE_VOLUME;
	memcpy(place->name, volume + AE_HINT_VOLUME_NAME, sizeof(place->name) - 1);
	for (axis = 0; axis < 3; axis++)
		place->at[axis] = real_of(u32(volume + AE_HINT_VOLUME_POSITION + 4 * axis));
	reader->out->guides[reader->open].place_count++;
}

/* a number written in the script */
static int number_of(struct node const *node, float *value)
{
	if (!(node->flags & NODE_PRIMITIVE))
		return 0;
	*value = real_of(node->data);
	return __builtin_isfinite(*value) && fabsf(*value) < 100000.0f;
}

/* (< (objects_distance_to_position (players) x y z) r) */
static void sphere_place(struct reader *reader, struct node const *arguments, int count)
{
	struct ae_hint_file_place *place = place_new(reader);
	struct node inner[ARGUMENTS_MOST];
	char const *name;
	float at[3], radius;
	int inner_count, axis;

	if (!place || count < 2 || !(name = call_of(reader, &arguments[0], inner, &inner_count)) ||
		strcmp(name, "objects_distance_to_position") || inner_count < 4 || !is_players(reader, &inner[0]) ||
		!number_of(&arguments[1], &radius) || radius <= 0.0f)
	{
		return;
	}
	for (axis = 0; axis < 3; axis++)
	{
		if (!number_of(&inner[1 + axis], &at[axis]))
			return;
	}
	memset(place, 0, sizeof(*place));
	place->kind = AE_HINT_PLACE_SPHERE;
	memcpy(place->at, at, sizeof(at));
	place->radius = radius;
	reader->out->guides[reader->open].place_count++;
}

static void guide_new(struct reader *reader, char const *what, struct node const *arguments, int count)
{
	struct ae_hint_file_guide *guide;
	int axis;

	reader->open = -1;
	if (reader->out->count >= AE_HINT_GUIDES_MOST)
		return;
	reader->open = reader->out->count++;
	guide = &reader->out->guides[reader->open];
	memset(guide, 0, sizeof(*guide));
	if (!strcmp(what, "position") && count >= 5)
	{
		guide->has_at = number_of(&arguments[2], &guide->at[0]) && number_of(&arguments[3], &guide->at[1]) &&
			number_of(&arguments[4], &guide->at[2]);
	}
	else if (!strcmp(what, "flag") && count >= 3 && (arguments[2].flags & NODE_PRIMITIVE) &&
		(arguments[2].data & 0xFFFFu) < reader->flags.count)
	{
		uint8_t const *flag = reader->flags.at + (arguments[2].data & 0xFFFFu) * AE_HINT_FLAG_BYTES;

		for (axis = 0; axis < 3; axis++)
			guide->at[axis] = real_of(u32(flag + AE_HINT_FLAG_POSITION + 4 * axis));
		guide->has_at = 1;
	}
	else if (!strcmp(what, "object") && count >= 3 && (arguments[2].flags & NODE_PRIMITIVE) &&
		(arguments[2].data & 0xFFFFu) < reader->names.count)
	{
		memcpy(guide->object, reader->names.at + (arguments[2].data & 0xFFFFu) * AE_HINT_OBJECT_NAME_BYTES,
			sizeof(guide->object) - 1);
	}
}

/* one expression and what is in it, each node once */
static void visit(struct reader *reader, uint32_t handle, int depth)
{
	struct node node, arguments[ARGUMENTS_MOST], child;
	char const *name;
	uint32_t index = handle & 0xFFFFu, next;
	int count, children;

	if (depth > DEPTH_MOST || !node_at(reader, handle, &node) || (reader->seen[index / 8] & (1u << (index % 8))))
		return;
	reader->seen[index / 8] |= (uint8_t)(1u << (index % 8));
	name = call_of(reader, &node, arguments, &count);
	if (!name)
		return;
	if (!strncmp(name, "breadcrumbs_activate_team_nav_point_", 36))
		guide_new(reader, name + 36, arguments, count);
	else if (!strncmp(name, "breadcrumbs_deactivate_", 23))
		reader->open = -1;
	else if (!strncmp(name, "volume_test_object", 18))
		volume_place(reader, arguments, count);
	else if (!strcmp(name, "<") || !strcmp(name, "<="))
		sphere_place(reader, arguments, count);
	/* (what waits for the player to leave is no place to go) */
	if (!strcmp(name, "not") || !node_at(reader, node.data, &child))
		return;
	/* (an argument seen before ends the chain: a damaged one may run in a loop) */
	for (next = child.next, children = 0; children < NODES_MOST && node_at(reader, next, &child) &&
		!(reader->seen[(next & 0xFFFFu) / 8] & (1u << ((next & 0xFFFFu) % 8))); children++)
	{
		visit(reader, next, depth + 1);
		next = child.next;
	}
}

int ae_hint_file_read(void const *tags, uint32_t bytes, uint32_t base, uint32_t scenario_address,
	struct ae_hint_file_guides *guides)
{
	static struct reader reader;
	static struct ae_hint_file_guides script_guides;
	uint8_t const *scenario, *syntax;
	uint32_t syntax_bytes, script;

	if (!guides)
		return 0;
	guides->count = 0;
	if (!tags)
		return 0;
	memset(&reader, 0, sizeof(reader));
	reader.tags = (uint8_t const *)tags;
	reader.bytes = bytes;
	reader.base = base;
	scenario = inside(&reader, scenario_address, AE_HINT_SCENARIO_BYTES);
	if (!scenario)
		return 0;
	syntax_bytes = u32(scenario + AE_HINT_SCENARIO_SYNTAX);
	syntax = inside(&reader, u32(scenario + AE_HINT_SCENARIO_SYNTAX + 12), syntax_bytes);
	reader.string_bytes = u32(scenario + AE_HINT_SCENARIO_STRINGS);
	reader.strings = inside(&reader, u32(scenario + AE_HINT_SCENARIO_STRINGS + 12), reader.string_bytes);
	if (!syntax || !reader.strings || syntax_bytes < SYNTAX_HEADER)
		return 0;
	reader.nodes = syntax + SYNTAX_HEADER;
	reader.node_count = (syntax_bytes - SYNTAX_HEADER) / NODE_BYTES;
	if (reader.node_count > NODES_MOST)
		reader.node_count = NODES_MOST;
	reader.names = block_at(&reader, scenario + AE_HINT_SCENARIO_OBJECT_NAMES, AE_HINT_OBJECT_NAME_BYTES, 4096);
	reader.volumes = block_at(&reader, scenario + AE_HINT_SCENARIO_TRIGGER_VOLUMES, AE_HINT_VOLUME_BYTES, 4096);
	reader.scripts = block_at(&reader, scenario + AE_HINT_SCENARIO_SCRIPTS, AE_HINT_SCRIPT_BYTES, SCRIPTS_MOST);
	reader.flags = block_at(&reader, scenario + AE_HINT_SCENARIO_FLAGS, AE_HINT_FLAG_BYTES, 4096);
	for (script = 0; script < reader.scripts.count; script++)
	{
		script_guides.count = 0;
		reader.out = &script_guides;
		reader.open = -1;
		memset(reader.seen, 0, sizeof(reader.seen));
		visit(&reader, u32(reader.scripts.at + script * AE_HINT_SCRIPT_BYTES + AE_HINT_SCRIPT_ROOT), 0);
		if (script_guides.count > guides->count)
			memcpy(guides, &script_guides, sizeof(*guides));
	}
	return guides->count;
}

int ae_hint_file_pick(struct ae_hint_file_guides const *guides, char const *done, char const *reached, int from_start)
{
	int at, next = 0;

	for (at = 0; at < guides->count; at++)
	{
		if (done[at])
			next = at + 1;
	}
	while (next < guides->count && !guides->guides[next].place_count && reached[next])
		next++;
	if (next >= guides->count || reached[next] || (!next && !from_start))
		return -1;
	return next;
}
