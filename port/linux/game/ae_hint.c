/*
AE_HINT.C

See ae_hint.h.
*/

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cseries.h"
#include "cutscene/cinematics.h"
#include "devices/devices.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "objects/objects.h"
#include "physics/collisions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_files.h"
#include "units/units.h"
#include "cache/cache_files.h"
#include "hs/hs_scenario_definitions.h"
#include "bots.h"
#include "ae_companion.h"
#include "ae_mark_calls.h"
#include "ae_mark_rules.h"
#include "sound/game_sound.h"
#include "ae_hint.h"
#include "ae_hint_file_rules.h"
#include "ae_hint_rules.h"
#include "mcc_cache_format.h"
#include "../src/ae_mcc.h"

void platform_log(char const *format, ...);
int config_boolean(char const *name);
long tag_loaded(long group_tag, const char *name);

/* (MCC's folder is a path of the host, not one of the game's drives) */
#undef fopen

/* the file's tag data is libc memory, not the engine's */
#undef malloc
#undef free

/* the layout ae_hint_file_rules reads is the engine's */
_Static_assert(offsetof(struct scenario, object_names) == AE_HINT_SCENARIO_OBJECT_NAMES, "scenario layout");
_Static_assert(offsetof(struct scenario, trigger_volumes) == AE_HINT_SCENARIO_TRIGGER_VOLUMES, "scenario layout");
_Static_assert(offsetof(struct scenario, hs_syntax_data) == AE_HINT_SCENARIO_SYNTAX, "scenario layout");
_Static_assert(offsetof(struct scenario, hs_string_constants) == AE_HINT_SCENARIO_STRINGS, "scenario layout");
_Static_assert(offsetof(struct scenario, hs_scripts) == AE_HINT_SCENARIO_SCRIPTS, "scenario layout");
_Static_assert(offsetof(struct scenario, cutscene_flags) == AE_HINT_SCENARIO_FLAGS, "scenario layout");
_Static_assert(sizeof(struct scenario_trigger_volume) == AE_HINT_VOLUME_BYTES, "volume layout");
_Static_assert(offsetof(struct scenario_trigger_volume, name) == AE_HINT_VOLUME_NAME, "volume layout");
_Static_assert(offsetof(struct scenario_trigger_volume, position) == AE_HINT_VOLUME_POSITION, "volume layout");
_Static_assert(sizeof(struct scenario_cutscene_flag) == AE_HINT_FLAG_BYTES, "flag layout");
_Static_assert(offsetof(struct scenario_cutscene_flag, position) == AE_HINT_FLAG_POSITION, "flag layout");
_Static_assert(sizeof(struct scenario_object_name) == AE_HINT_OBJECT_NAME_BYTES, "object name layout");
_Static_assert(sizeof(struct hs_script) == AE_HINT_SCRIPT_BYTES, "script layout");
_Static_assert(offsetof(struct hs_script, root_expression_index) == AE_HINT_SCRIPT_ROOT, "script layout");

/* the level's state, each read by the file that owns it (ae_hint_threads.inc, ae_hint_guide.inc, ae_hint_nav.inc) */
int ae_hint_threads_waiting(long *conditions, int most);
int ae_hint_threads_node(void *context, long expression, struct ae_hint_node *node);
int ae_hint_guide_next(int at, short team, real_point3d *position);
int ae_hint_nav_next(int at, short local_player, real_point3d *position);

enum
{
	HINT_WAITS_MOST = 256,
	HINT_TARGETS_MOST = 32,
	HINT_CANDIDATES_MOST = 128,
	HINT_TRAIL_MOST = 2048,
	HINT_FOES_MOST = 64,
	HINT_POINTS_MOST = 512
};

/* the tour's game speed */
#define HINT_TOUR_SPEED 8.0f

/* the tour's comparisons: the finder without the file, the file's point alone, both; and the sources each leaves out */
enum { HINT_BY_SCRIPTS = 0, HINT_BY_FILE, HINT_BY_BOTH, HINT_BY };

#define HINT_WITHOUT_SCRIPTS ((1u << AE_HINT_SOURCE_GUIDE) | (1u << AE_HINT_SOURCE_FILE))

#define HINT_VOLUMES_MOST 256
#define HINT_FOES_MOST 64
/* an enemy this near the player is a fight; a kill this near is progress */
#define HINT_COMBAT_RANGE 15.0f
#define HINT_KILL_RANGE 40.0f

/* the walk maps: to the player, to a guide point (the tour's comparison) */
enum { HINT_MAP_PLAYER = 0, HINT_MAP_POINT };

struct hint_place
{
	int kind;       /* AE_HINT_TARGET_, or -1 a point */
	long index;
	real_point3d at;
};

/* a section change of the level (scenario_definitions.h's bsp_switch_trigger_volumes; players.c has its own of the same) */
struct hint_section_change
{
	short volume;
	short from, to;
	short flag;
};

/* the scripts' waits and when each was first seen */
static struct
{
	long conditions[HINT_WAITS_MOST], since[HINT_WAITS_MOST];
	int count;
} waits;

static struct
{
	struct ae_hint_candidate candidates[HINT_CANDIDATES_MOST];
	struct hint_place places[HINT_CANDIDATES_MOST];
	int count;
} found;

/* where the player has been on this level, a point every 2 units */
static struct
{
	real_point3d points[HINT_TRAIL_MOST];
	int count, next;
	long scenario, time;
	/* the level's sections the player has been in, by bit */
	unsigned long sections;
	/* where he was first seen */
	real_point3d start;
	/* the level's trigger volumes he has been in, by bit, and its name */
	unsigned long volumes[HINT_VOLUMES_MOST / 32];
	char level[256];
} trail, trail_saved;

/* THE LEAD (game.companions_hints) */
static struct
{
	/* the trail and the clock run: the setting is on, or DEV MODE asked */
	int running, asked, forced;
	struct ae_hint_state clock;
	/* the leading member, NONE; its goal and where it came from; whether its start was said */
	long slot;
	real_point3d goal;
	int source, spoke, waiting;
	/* what the last look saw */
	int looked, checkpoint, reverted;
	long bsp, order, foes[HINT_FOES_MOST];
	unsigned long nav;
	float vitality;
	int foe_count;
	/* the last tick the log said what starts the clock over */
	long said;
} lead = { 0 };

/* the guide points of the player's own MCC file for this level */
static struct
{
	/* the level they were read for */
	char level[256];
	struct ae_hint_file_guides guides;
} file_guides;

static struct
{
	int seconds;
	long next_time;
	/* by HINT_BY_ */
	int right[3], wrong[3], none[3];
	int seen, tries;
	real_point3d point;
} tour;

static real distance(real_point3d const *a, real_point3d const *b)
{
	real x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;

	return (real)sqrt(x * x + y * y + z * z);
}

static void trail_add(real_point3d const *at)
{
	int last = (trail.next + HINT_TRAIL_MOST - 1) % HINT_TRAIL_MOST;

	if (trail.count && distance(&trail.points[last], at) < 2.0f)
		return;
	if (!trail.count)
		trail.start = *at;
	trail.points[trail.next] = *at;
	trail.next = (trail.next + 1) % HINT_TRAIL_MOST;
	if (trail.count < HINT_TRAIL_MOST)
		trail.count++;
}

/* the local player on foot or in a seat; its place */
static struct player_datum *hint_player(short *local, real_point3d *at)
{
	long index;
	struct player_datum *player;
	struct unit_datum *unit;

	*local = local_player_get_next(NONE);
	if (*local == NONE)
		return NULL;
	index = local_player_get_player_index(*local);
	player = index == NONE ? NULL : player_try_and_get(index);
	unit = player ? unit_try_and_get(player->unit_index) : NULL;
	if (!unit || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return NULL;
	object_get_origin(player->unit_index, at);
	return player;
}

/* the waits as they are now: those gone forgotten, new ones as of now */
static void waits_look(long now)
{
	static long conditions[HINT_WAITS_MOST], since[HINT_WAITS_MOST];
	int count = ae_hint_threads_waiting(conditions, HINT_WAITS_MOST), at, was;

	for (at = 0; at < count; at++)
	{
		since[at] = now;
		for (was = 0; was < waits.count; was++)
		{
			if (waits.conditions[was] == conditions[at] && waits.since[was] <= now)
				since[at] = waits.since[was];
		}
	}
	memcpy(waits.conditions, conditions, sizeof(conditions[0]) * (size_t)count);
	memcpy(waits.since, since, sizeof(since[0]) * (size_t)count);
	waits.count = count;
}

static struct ae_hint_candidate *candidate_new(int source, int kind, long index, struct hint_place **place)
{
	int at = found.count;

	if (at >= HINT_CANDIDATES_MOST)
		return NULL;
	found.count++;
	memset(&found.candidates[at], 0, sizeof(found.candidates[at]));
	memset(&found.places[at], 0, sizeof(found.places[at]));
	found.candidates[at].source = source;
	found.candidates[at].walk = -1.0f;
	found.places[at].kind = kind;
	found.places[at].index = index;
	*place = &found.places[at];
	return &found.candidates[at];
}

static void candidate_point(int source, int kind, long index, real_point3d const *point, int negated)
{
	struct hint_place *place;
	struct ae_hint_candidate *candidate = candidate_new(source, kind, index, &place);

	if (!candidate)
		return;
	place->at = *point;
	candidate->negated = negated;
	candidate->walk = ae_bots_walk_length(HINT_MAP_PLAYER, point, &place->at, &candidate->floor);
}

/* a point of a volume, by its shares of the volume's sides */
static void volume_point(struct scenario_trigger_volume const *volume, real x, real y, real z, real_point3d *point)
{
	if (volume->type == _scenario_trigger_volume_type_axis_aligned)
	{
		point->x = volume->bounds.x0 + x * (volume->bounds.x1 - volume->bounds.x0);
		point->y = volume->bounds.y0 + y * (volume->bounds.y1 - volume->bounds.y0);
		point->z = volume->bounds.z0 + z * (volume->bounds.z1 - volume->bounds.z0);
	}
	else
	{
		real_vector3d const *forward = &volume->forward, *up = &volume->up;
		real_vector3d left;

		left.i = up->j * forward->k - up->k * forward->j;
		left.j = up->k * forward->i - up->i * forward->k;
		left.k = up->i * forward->j - up->j * forward->i;
		x *= volume->extents.i;
		y *= volume->extents.j;
		z *= volume->extents.k;
		point->x = volume->position.x + forward->i * x + left.i * y + up->i * z;
		point->y = volume->position.y + forward->j * x + left.j * y + up->j * z;
		point->z = volume->position.z + forward->k * x + left.k * y + up->k * z;
	}
}

static void candidate_volume(long index, int negated, real_point3d const *player)
{
	struct scenario *scenario = global_scenario_get();
	struct scenario_trigger_volume const *volume;
	struct hint_place *place;
	struct ae_hint_candidate *candidate;
	int x, y, z, at;

	if (index < 0 || index >= scenario->trigger_volumes.count)
		return;
	volume = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, index, struct scenario_trigger_volume);
	candidate = candidate_new(AE_HINT_SOURCE_PLACE, AE_HINT_TARGET_VOLUME, index, &place);
	if (!candidate)
		return;
	volume_point(volume, 0.5f, 0.5f, 0.5f, &place->at);
	candidate->negated = negated;
	candidate->inside = scenario_trigger_volume_test_point((short)index, player);
	if (candidate->negated || candidate->inside)
		return;
	for (at = 0; at < trail.count && !candidate->visited; at++)
		candidate->visited = scenario_trigger_volume_test_point((short)index, &trail.points[at]);
	/* (the nearest of the volume's floors by the walk: a volume may hang over a gap or span a wall) */
	for (z = 0; z < 2; z++)
	{
		for (x = 0; x < 4; x++)
		{
			for (y = 0; y < 4; y++)
			{
				real_point3d probe, ground;
				real walk;
				int floor;

				volume_point(volume, (real)(2 * x + 1) / 8.0f, (real)(2 * y + 1) / 8.0f, z ? 0.9f : 0.3f, &probe);
				walk = ae_bots_walk_length(HINT_MAP_PLAYER, &probe, &ground, &floor);
				if (!floor)
					continue;
				candidate->floor = TRUE;
				if (walk >= 0.0f && (candidate->walk < 0.0f || walk < candidate->walk))
				{
					candidate->walk = walk;
					place->at = ground;
				}
			}
		}
	}
}

/* a device group's switches: each control that moves it */
static int candidate_group(long group, int negated)
{
	struct object_iterator iterator;
	struct device_datum *device;
	int count = 0;

	object_iterator_new(&iterator, _object_mask_control, 0);
	while ((device = (struct device_datum *)object_iterator_next(&iterator)) != NULL)
	{
		real_point3d at;

		if (device->device.position_group_index != group)
			continue;
		object_get_origin(iterator.index, &at);
		candidate_point(AE_HINT_SOURCE_SWITCH, AE_HINT_TARGET_GROUP, group, &at, negated);
		count++;
	}
	return count;
}

static void candidate_device(long name, int negated)
{
	long object = object_index_from_name_index((short)name);
	struct device_datum *device = (struct device_datum *)object_try_and_get_and_verify_type(object, _object_mask_device);
	real_point3d at;

	if (!device)
		return;
	/* (its switch; with none, the door itself is walked to) */
	if (device->device.position_group_index != NONE && candidate_group(device->device.position_group_index, negated))
		return;
	object_get_origin(object, &at);
	candidate_point(object_try_and_get_and_verify_type(object, _object_mask_control) ? AE_HINT_SOURCE_SWITCH : AE_HINT_SOURCE_PLACE,
		AE_HINT_TARGET_DEVICE, name, &at, negated);
}

/* the ways out of the section the player is in */
static void candidate_exits(real_point3d const *player)
{
	struct scenario *scenario = global_scenario_get();
	int at;

	for (at = 0; at < scenario->bsp_switch_trigger_volumes.count; at++)
	{
		struct hint_section_change const *change = TAG_BLOCK_GET_ELEMENT(&scenario->bsp_switch_trigger_volumes, at, struct hint_section_change);
		int was = found.count;

		if (change->from != global_structure_bsp_index || change->to == change->from || change->to < 0 || change->to > 31)
			continue;
		candidate_volume(change->volume, FALSE, player);
		if (found.count == was)
			continue;
		found.candidates[was].source = AE_HINT_SOURCE_EXIT;
		found.candidates[was].visited = (trail.sections & (1UL << change->to)) != 0;
	}
}

static int target_known(struct ae_hint_target const *target, struct ae_hint_target const *known, int count)
{
	int at;

	for (at = 0; at < count; at++)
	{
		if (known[at].kind == target->kind && known[at].index == target->index && known[at].negated == target->negated)
			return TRUE;
	}
	return FALSE;
}

/* ---------- the guide points of the player's MCC level file */

/* the level's mission, when it is one of the campaign's */
static int mission_name(char *mission, unsigned int size)
{
	static char const *const missions[] = { "a10", "a30", "a50", "b30", "b40", "c10", "c20", "c40", "d20", "d40" };
	char const *name = cache_file_loaded_map_name(), *leaf, *at;
	int index, letter;

	if (!name)
		return FALSE;
	leaf = name;
	for (at = name; *at; at++)
	{
		if (*at == '\\' || *at == '/')
			leaf = at + 1;
	}
	for (index = 0; index < (int)(sizeof(missions) / sizeof(missions[0])); index++)
	{
		for (letter = 0; letter < 3 && (leaf[letter] | 0x20 * (letter == 0)) == missions[index][letter]; letter++)
			;
		if (letter == 3 && (!leaf[3] || leaf[3] == '@'))
		{
			snprintf(mission, size, "%s", missions[index]);
			return TRUE;
		}
	}
	return FALSE;
}

static int file_read(void *context, uint32_t offset, uint32_t bytes, void *out)
{
	return offset <= 0x7FFFFFFFu && !fseek((FILE *)context, (long)offset, SEEK_SET) &&
		fread(out, 1, bytes, (FILE *)context) == bytes;
}

/* the mission's level file in the player's own MCC, whatever level of it is played; NULL without MCC */
static FILE *file_open(char const *mission, struct mcc_cache_source *source)
{
	char root[AE_MCC_PATH_SIZE], path[AE_MCC_PATH_SIZE + 32];
	FILE *file;
	long size;

	if (ae_mcc_use() == AE_MCC_USE_NO || !ae_mcc_copy_root(root, sizeof(root)))
		return NULL;
	snprintf(path, sizeof(path), "%s/halo1/maps/%s.map", root, mission);
	file = fopen(path, "rb");
	if (file && (fseek(file, 0, SEEK_END) || (size = ftell(file)) < 0))
	{
		fclose(file);
		file = NULL;
	}
	if (file)
	{
		source->context = file;
		source->read = file_read;
		source->size = (uint64_t)size;
	}
	return file;
}

/* the guide points of that file. None without MCC, on another level, or from a damaged file */
static void file_guides_read(void)
{
	static struct mcc_cache_report report;
	unsigned char header[MCC_CACHE_HEADER_BYTES];
	struct mcc_cache_source source;
	struct mcc_cache_identity identity;
	char mission[8];
	FILE *file;
	void *tags = NULL;

	snprintf(file_guides.level, sizeof(file_guides.level), "%s", cache_file_loaded_map_name());
	file_guides.guides.count = 0;
	if (!mission_name(mission, sizeof(mission)))
		return;
	file = file_open(mission, &source);
	if (!file)
	{
		platform_log("hint: no MCC file to read for %s", mission);
		return;
	}
	if (source.read(source.context, 0, sizeof(header), header) &&
		mcc_cache_identify(header, sizeof(header), source.size, &identity) == MCC_CACHE_OK && !identity.scenario_type &&
		(tags = malloc(identity.tag_data_size)) != NULL &&
		mcc_cache_load(&source, tags, identity.tag_data_size, &report) == MCC_CACHE_OK)
	{
		unsigned char const *entry = (unsigned char const *)tags + 0x28 + (report.scenario_handle & 0xFFFF) * 0x20;
		uint32_t address;

		/* (the reader has checked the scenario's entry is in the index) */
		memcpy(&address, entry + 0x14, sizeof(address));
		ae_hint_file_read(tags, identity.tag_data_size, report.tag_base, address, &file_guides.guides);
	}
	free(tags);
	fclose(file);
	platform_log("hint: %d guide points in the MCC file of %s", file_guides.guides.count, mission);
}

/* the level's volume of a file's place: the same name at the same spot; NONE */
static long file_volume(struct ae_hint_file_place const *place)
{
	struct scenario *scenario = global_scenario_get();
	long index;

	for (index = 0; index < scenario->trigger_volumes.count; index++)
	{
		struct scenario_trigger_volume const *volume = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, index,
			struct scenario_trigger_volume);
		real_point3d there;

		there.x = place->at[0];
		there.y = place->at[1];
		there.z = place->at[2];
		if (!strncmp(volume->name, place->name, TAG_STRING_LENGTH) && distance(&volume->position, &there) < 1.0f)
			return index;
	}
	return NONE;
}

/* where a file's guide point is now; 0 when it stands on nothing here */
static int file_point(struct ae_hint_file_guide const *guide, real_point3d *point)
{
	struct scenario *scenario = global_scenario_get();
	long index;

	if (guide->has_at)
	{
		point->x = guide->at[0];
		point->y = guide->at[1];
		point->z = guide->at[2];
		return TRUE;
	}
	for (index = 0; guide->object[0] && index < scenario->object_names.count; index++)
	{
		struct scenario_object_name const *named = TAG_BLOCK_GET_ELEMENT(&scenario->object_names, index,
			struct scenario_object_name);
		long object;
		real radius;

		if (strncmp(named->name, guide->object, TAG_STRING_LENGTH))
			continue;
		object = object_index_from_name_index((short)index);
		if (!object_try_and_get(object))
			return FALSE;
		object_get_bounding_sphere(object, point, &radius);
		return TRUE;
	}
	return FALSE;
}

/* whether the player has been watched since the level's start */
static int from_start(void)
{
	struct scenario *scenario = global_scenario_get();
	long index;

	for (index = 0; trail.count && index < scenario->players.count; index++)
	{
		struct player_starting_location const *start = TAG_BLOCK_GET_ELEMENT(&scenario->players, index,
			struct player_starting_location);

		if (distance(&start->position, &trail.start) < 10.0f)
			return TRUE;
	}
	return FALSE;
}

static void candidate_file(real_point3d const *player)
{
	static char done[AE_HINT_GUIDES_MOST], reached[AE_HINT_GUIDES_MOST];
	real_point3d point;
	int guide, place, at, next;

	if (strncmp(file_guides.level, cache_file_loaded_map_name(), sizeof(file_guides.level) - 1))
		file_guides_read();
	memset(done, 0, sizeof(done));
	memset(reached, 0, sizeof(reached));
	for (guide = 0; guide < file_guides.guides.count; guide++)
	{
		struct ae_hint_file_guide const *shown = &file_guides.guides.guides[guide];
		int has_point = file_point(shown, &point);

		if (has_point)
		{
			reached[guide] = distance(player, &point) < 2.5f;
			for (at = 0; at < trail.count && !reached[guide]; at++)
				reached[guide] = distance(&trail.points[at], &point) < 2.5f;
		}
		for (place = 0; place < shown->place_count && !done[guide]; place++)
		{
			struct ae_hint_file_place const *end = &shown->places[place];
			long volume = end->kind == AE_HINT_PLACE_VOLUME ? file_volume(end) : NONE;
			real_point3d centre;

			centre.x = end->at[0];
			centre.y = end->at[1];
			centre.z = end->at[2];
			/* (the trail, and where he is now) */
			for (at = -1; at < trail.count && !done[guide]; at++)
			{
				real_point3d const *was = at < 0 ? player : &trail.points[at];

				if (end->kind == AE_HINT_PLACE_SPHERE)
					done[guide] = distance(was, &centre) < end->radius;
				else if (volume != NONE)
					done[guide] = scenario_trigger_volume_test_point((short)volume, was);
			}
		}
	}
	next = ae_hint_file_pick(&file_guides.guides, done, reached, from_start());
	if (file_guides.guides.count)
	{
		platform_log("hint: file point %d of %d next (watched from the start %d)", next, file_guides.guides.count, from_start());
	}
	if (next >= 0 && file_point(&file_guides.guides.guides[next], &point))
		candidate_point(AE_HINT_SOURCE_FILE, -1, next, &point, FALSE);
}

/* every place the level may want the player at; 0 when there is no player or no walkable ground under it */
static int hint_find(void)
{
	static struct ae_hint_target known[HINT_CANDIDATES_MOST];
	struct ae_hint_target targets[HINT_TARGETS_MOST];
	struct player_datum *player;
	real_point3d position, point;
	short local;
	long now = game_time_get();
	int wait, at, known_count = 0;

	found.count = 0;
	player = hint_player(&local, &position);
	if (!player || !ae_bots_walk_map(HINT_MAP_PLAYER, &position, TRUE))
		return FALSE;
	for (at = ae_hint_guide_next(-1, player->team_index, &point); at >= 0; at = ae_hint_guide_next(at, player->team_index, &point))
		candidate_point(AE_HINT_SOURCE_GUIDE, -1, at, &point, FALSE);
	for (at = ae_hint_nav_next(-1, local, &point); at >= 0; at = ae_hint_nav_next(at, local, &point))
		candidate_point(AE_HINT_SOURCE_NAV, -1, at, &point, FALSE);
	waits_look(now);
	for (wait = 0; wait < waits.count; wait++)
	{
		int count = ae_hint_scan(ae_hint_threads_node, NULL, waits.conditions[wait], targets, HINT_TARGETS_MOST);

		for (at = 0; at < count; at++)
		{
			int was = found.count;

			if (target_known(&targets[at], known, known_count) || known_count >= HINT_CANDIDATES_MOST)
				continue;
			known[known_count++] = targets[at];
			if (targets[at].kind == AE_HINT_TARGET_VOLUME)
				candidate_volume(targets[at].index, targets[at].negated, &position);
			else if (targets[at].kind == AE_HINT_TARGET_GROUP)
				candidate_group(targets[at].index, targets[at].negated);
			else
				candidate_device(targets[at].index, targets[at].negated);
			for (; was < found.count; was++)
				found.candidates[was].age = now - waits.since[wait];
		}
	}
	candidate_exits(&position);
	/* (last: the others stay where they are in the list) */
	candidate_file(&position);
	return TRUE;
}

static char const *place_name(struct hint_place const *place)
{
	struct scenario *scenario = global_scenario_get();

	if (place->kind == AE_HINT_TARGET_VOLUME && place->index >= 0 && place->index < scenario->trigger_volumes.count)
		return TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, place->index, struct scenario_trigger_volume)->name;
	return place->kind == AE_HINT_TARGET_DEVICE ? "device" : place->kind == AE_HINT_TARGET_GROUP ? "switch" : "point";
}

static void log_candidates(int goal)
{
	int at, floor;

	for (at = 0; at < found.count; at++)
	{
		struct hint_place const *place = &found.places[at];

		platform_log("hint: %s %s %s #%ld at %.1f %.1f %.1f walk %.1f age %ld between %.1f: %s", at == goal ? "GOAL" : "    ",
			ae_hint_source_name(found.candidates[at].source), place_name(place), place->index, place->at.x, place->at.y, place->at.z,
			found.candidates[at].walk, found.candidates[at].age,
			ae_bots_walk_length(HINT_MAP_POINT, &place->at, NULL, &floor), ae_hint_drop_name(ae_hint_drop(&found.candidates[at])));
	}
}

int ae_hint_say(char *text, unsigned int size)
{
	int goal;

	lead.asked = 1;

	if (!hint_find())
	{
		snprintf(text, size, "no player on walkable ground (is there a squad?)");
		return 0;
	}
	goal = ae_hint_choose(found.candidates, found.count, 0);
	log_candidates(goal);
	if (goal < 0)
	{
		snprintf(text, size, "no goal among %d candidates", found.count);
		return 0;
	}
	snprintf(text, size, "%s %s at %.1f %.1f %.1f, a walk of %.0f", ae_hint_source_name(found.candidates[goal].source),
		place_name(&found.places[goal]), found.places[goal].at.x, found.places[goal].at.y, found.places[goal].at.z,
		found.candidates[goal].walk);
	return 1;
}

/* ---------- the lead */

int ae_hint_leading(long slot)
{
	return lead.running && slot == lead.slot &&
		(lead.clock.phase == AE_HINT_LEADING || lead.clock.phase == AE_HINT_WAITING);
}

int ae_hint_lead(long slot, float goal[3], int *stand)
{
	long unit_index;
	short local;
	real_point3d at, leader;
	long now = game_time_get();

	if (!ae_hint_leading(slot))
		return 0;
	goal[0] = lead.goal.x;
	goal[1] = lead.goal.y;
	goal[2] = lead.goal.z;
	*stand = lead.clock.phase == AE_HINT_WAITING;
	unit_index = bots_squad_hint_unit(slot);
	if (!*stand && lead.spoke && unit_index != NONE && hint_player(&local, &at))
	{
		object_get_origin(unit_index, &leader);
		*stand = ae_hint_looking_back(lead.clock.started, now, distance(&leader, &at));
	}
	return 1;
}

long ae_hint_leader(short local_player_index, long *since)
{
	if (game_engine_running() || !lead.spoke || !ae_hint_leading(lead.slot) || local_player_index != local_player_get_next(NONE))
		return NONE;
	*since = lead.clock.started;
	return bots_squad_hint_unit(lead.slot);
}

/* the leader's line: the marines' "advance" from the level's own sounds, else the squad's call sound */
static char const *lead_say(long unit_index, long slot)
{
	static char const *const lines[] = {
		"sound\\dialog\\marines\\aussie\\conditional\\combat2\\groupcomm\\advance",
		"sound\\dialog\\marines\\bisenti\\conditional\\combat2\\groupcomm\\advance",
		"sound\\dialog\\marines\\fitzgerald\\conditional\\combat2\\groupcomm\\advance",
		"sound\\dialog\\marines\\mendoza\\conditional\\combat2\\groupcomm\\advance",
		"sound\\dialog\\sarge2\\conditional\\combat2\\groupcomm\\advance",
		"sound\\dialog\\sargeant\\conditional\\combat2\\groupcomm\\advance",
	};
	long definitions[NUMBEROF(lines)];
	unsigned int have = 0;
	struct object_marker marker;
	real_point3d position;
	real_vector3d forward = *global_forward3d;
	short node = 0;
	int at, voice;

	for (at = 0; at < NUMBEROF(lines); at++)
	{
		/* ('snd!': sound/sound_definitions.h SOUND_DEFINITION_TAG) */
		definitions[at] = tag_loaded('snd!', lines[at]);
		if (definitions[at] != NONE)
			have |= 1u << at;
	}
	voice = ae_hint_voice(have, slot);
	if (voice < 0 || unit_index == NONE)
	{
		ae_marks_tone(AE_MARK_KIND_PLACE);
		return "call sound";
	}
	object_get_origin(unit_index, &position);
	if (object_get_marker_by_name(unit_index, "head", &marker, 1))
	{
		node = marker.node_index;
		position = marker.node_matrix.position;
		forward = marker.node_matrix.forward;
	}
	object_impulse_sound_new(unit_index, definitions[voice], node, &position, &forward, 1.0f);
	return "advance line";
}

/* the lead's line in the log at its end, and no member leads */
static void lead_ended(int reason)
{
	long unit_index = lead.slot != NONE ? bots_squad_hint_unit(lead.slot) : NONE;
	real_point3d at = lead.goal;

	if (unit_index != NONE)
		object_get_origin(unit_index, &at);
	if (lead.spoke)
		platform_log("hint: lead end: %s, leader %.1f from the goal (%s)", ae_hint_end_name(reason), distance(&at, &lead.goal),
			ae_hint_source_name(lead.source));
	else
		platform_log("hint: no lead: %s", ae_hint_end_name(reason));
	lead.slot = NONE;
	lead.spoke = 0;
}

static void lead_stop(int reason, long now)
{
	ae_hint_clock_end(&lead.clock, reason, now);
	lead_ended(reason);
}

void ae_hint_lead_walk(long slot, int going)
{
	long unit_index;
	real_point3d at;

	if (!ae_hint_leading(slot))
		return;
	if (!going)
	{
		lead_stop(AE_HINT_END_NO_PATH, game_time_get());
		return;
	}
	unit_index = bots_squad_hint_unit(slot);
	if (lead.spoke || unit_index == NONE)
		return;
	lead.spoke = 1;
	object_get_origin(unit_index, &at);
	platform_log("hint: lead start: %s, %.1f to the goal at %.1f %.1f %.1f, member %ld, FOLLOW over it, %s", ae_hint_source_name(lead.source),
		distance(&at, &lead.goal), lead.goal.x, lead.goal.y, lead.goal.z, slot + 1, lead_say(unit_index, slot));
}

/* a goal and a member to lead there */
static void lead_begin(real_point3d const *player, long now)
{
	long slot = bots_squad_hint_nearest(player);
	int goal;

	lead.slot = NONE;
	lead.spoke = 0;
	if (slot == NONE || !hint_find() || (goal = ae_hint_choose(found.candidates, found.count, 0)) < 0)
	{
		lead_stop(slot == NONE ? AE_HINT_END_LEADER_LOST : AE_HINT_END_NO_GOAL, now);
		return;
	}
	lead.slot = slot;
	lead.goal = found.places[goal].at;
	lead.source = found.candidates[goal].source;
	ae_hint_clock_began(&lead.clock, now);
}

/* whether nothing stands between the two units' heads: an enemy in a closed room near the player is no fight */
static int in_sight(long unit_index, long foe_index)
{
	struct collision_result collision;
	real_point3d from, to;
	real_vector3d vector;

	unit_get_head_position(unit_index, &from);
	unit_get_head_position(foe_index, &to);
	vector.i = to.x - from.x;
	vector.j = to.y - from.y;
	vector.k = to.z - from.z;
	return !collision_test_vector(_collision_test_for_line_of_sight_flags & ~FLAG(_collision_test_objects_vehicles_bit),
		&from, &vector, NONE, &collision);
}

/* what the player has done since the last look: progress, a fight, an order */
static void lead_look(struct ae_hint_events *events, struct player_datum *player, real_point3d const *at)
{
	struct scenario *scenario = global_scenario_get();
	struct object_datum *unit = (struct object_datum *)object_get(player->unit_index);
	struct data_iterator iterator;
	struct player_datum *other;
	static long foes[HINT_FOES_MOST];
	long count, index, order;
	unsigned long nav = 2166136261UL;
	real_point3d point;
	float vitality = unit->object.body_vitality + unit->object.shield_vitality;
	int standing, guide;
	short local = local_player_get_next(NONE);

	/* (a passenger is taken where the driver goes) */
	if (unit->object.parent_object_index != NONE)
	{
		struct unit_datum *ridden = unit_try_and_get(unit->object.parent_object_index);

		events->nobody |= !ridden || ridden->unit.driver_object_index != player->unit_index;
	}
	/* (another player of this game, not the squad's: co-op has no lead) */
	data_iterator_new(&iterator, player_data);
	while ((other = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (other != player && !bots_machine_is_bot(other->network_player_data.machine_index))
			events->nobody = 1;
	}
	for (index = 0; index < scenario->trigger_volumes.count && index < HINT_VOLUMES_MOST; index++)
	{
		if (!(trail.volumes[index / 32] & (1UL << (index % 32))) && scenario_trigger_volume_test_point((short)index, at))
		{
			trail.volumes[index / 32] |= 1UL << (index % 32);
			events->volume = 1;
		}
	}
	for (guide = ae_hint_guide_next(-1, player->team_index, &point); guide >= 0;
		guide = ae_hint_guide_next(guide, player->team_index, &point))
		nav = (nav ^ (unsigned long)(guide + 1)) * 16777619UL;
	for (guide = ae_hint_nav_next(-1, local, &point); guide >= 0; guide = ae_hint_nav_next(guide, local, &point))
		nav = (nav ^ (unsigned long)(guide + 1001)) * 16777619UL;
	/* (an enemy of the last look dead now; an enemy near, with nothing between, is a fight) */
	for (index = 0; index < lead.foe_count; index++)
	{
		struct object_datum *foe = (struct object_datum *)object_try_and_get(lead.foes[index]);

		if (foe && TEST_FLAG(foe->object.damage_flags, _object_dead_bit))
			events->kill = 1;
	}
	lead.foe_count = 0;
	count = ae_companion_foes(foes, HINT_FOES_MOST);
	for (index = 0; index < count; index++)
	{
		object_get_origin(foes[index], &point);
		if (distance(at, &point) < HINT_KILL_RANGE)
			lead.foes[lead.foe_count++] = foes[index];
		if (!events->combat && distance(at, &point) < HINT_COMBAT_RANGE && in_sight(player->unit_index, foes[index]))
			events->combat = 1;
	}
	order = bots_squad_hint_order(&standing);
	events->order = standing || order != lead.order;
	events->bsp = global_structure_bsp_index != lead.bsp;
	events->nav = nav != lead.nav;
	events->damage = vitality < lead.vitality - 0.01f;
	/* (the first look has nothing to compare with) */
	if (!lead.looked)
		events->order = events->bsp = events->nav = events->damage = events->volume = 0;
	lead.order = order;
	lead.bsp = global_structure_bsp_index;
	lead.nav = nav;
	lead.vitality = vitality;
	lead.looked = 1;
}

/* what starts the clock over, at most every 10 s, and only once it had run for 10 */
static void lead_say_reset(struct ae_hint_events const *events, long quiet, long now)
{
	if (quiet < 10 * TICKS_PER_SECOND || now - lead.said < 10 * TICKS_PER_SECOND)
		return;
	lead.said = now;
	platform_log("hint: the clock starts over after %ld s:%s%s%s%s%s%s%s%s%s%s", quiet / TICKS_PER_SECOND,
		events->nobody ? " nobody to lead" : "", events->combat ? " combat" : "", events->order ? " order" : "",
		events->damage ? " damage" : "", events->kill ? " kill" : "", events->bsp ? " section" : "",
		events->volume ? " new ground" : "", events->nav ? " nav point" : "", events->checkpoint ? " checkpoint" : "",
		events->cutscene ? " cutscene" : "");
}

static void lead_run(long now)
{
	struct ae_hint_events events = { 0 };
	struct player_datum *player;
	real_point3d at;
	short local;
	long slot;
	int leading = lead.clock.phase == AE_HINT_LEADING || lead.clock.phase == AE_HINT_WAITING;

	events.checkpoint = lead.checkpoint;
	events.reverted = lead.reverted;
	lead.checkpoint = lead.reverted = 0;
	events.cutscene = cinematic_in_progress();
	player = hint_player(&local, &at);
	if (player)
		lead_look(&events, player, &at);
	for (slot = 0; slot < AE_COMPANION_MOST; slot++)
		events.combat |= bots_squad_member_fighting(slot);
	if (!player || bots_squad_hint_nearest(&at) == NONE)
		events.nobody = 1;
	else if (leading)
	{
		long unit_index = bots_squad_hint_unit(lead.slot);

		events.leader_lost = unit_index == NONE;
		if (!events.leader_lost)
		{
			real_point3d leader;

			object_get_origin(unit_index, &leader);
			events.arrived = distance(&at, &lead.goal) < AE_HINT_ARRIVED;
			events.behind = ae_hint_behind(distance(&at, &leader), distance(&at, &lead.goal), distance(&leader, &lead.goal),
				lead.clock.phase == AE_HINT_WAITING);
		}
	}
	{
		long quiet = now - lead.clock.progress;

		ae_hint_clock(&lead.clock, &events, now);
		if (!leading && lead.clock.progress == now)
			lead_say_reset(&events, quiet, now);
	}
	if (lead.clock.ended != AE_HINT_END_NONE)
		lead_ended(lead.clock.ended);
	else if (lead.clock.call)
	{
		long unit_index = bots_squad_hint_unit(lead.slot);

		if (lead.spoke && unit_index != NONE)
			platform_log("hint: lead waits, calls back (%s)", lead_say(unit_index, lead.slot));
	}
	/* (DEV MODE's waits for the level to let the player go and a member to be there) */
	if (lead.forced && player && !events.cutscene && bots_squad_hint_nearest(&at) != NONE)
	{
		if (lead.slot != NONE)
			lead_stop(AE_HINT_END_FORCED, now);
		lead_begin(&at, now);
		lead.forced = 0;
	}
	else if (lead.clock.start && player)
	{
		platform_log("hint: stuck %ld s at %.1f %.1f %.1f", (now - lead.clock.progress) / TICKS_PER_SECOND, at.x, at.y, at.z);
		lead_begin(&at, now);
	}
}

int ae_hint_now(char *text, unsigned int size)
{
	lead.asked = lead.forced = 1;
	snprintf(text, size, "a lead asked for (see the log)");
	return 1;
}

void ae_hint_checkpoint(void)
{
	if (!lead.running)
		return;
	trail_saved = trail;
	lead.checkpoint = 1;
}

void ae_hint_reverted(void)
{
	if (!lead.running)
		return;
	/* (the places visited since the saved point are not visited; none saved on this level: none at all) */
	if (!strcmp(trail_saved.level, trail.level) && trail_saved.time <= trail.time)
		trail = trail_saved;
	else
		memset(&trail, 0, sizeof(trail));
	lead.reverted = 1;
	lead.looked = 0;
	lead.foe_count = 0;
}

/* ---------- DEV MODE's tour */

int ae_hint_tour(int seconds, char *text, unsigned int size)
{
	if (!seconds)
	{
		snprintf(text, size, "tour ended: %d right, %d wrong, %d none of %d", tour.right[HINT_BY_BOTH], tour.wrong[HINT_BY_BOTH],
			tour.none[HINT_BY_BOTH], tour.seen);
		if (tour.seconds)
			game_time_set_speed(1.0f);
		memset(&tour, 0, sizeof(tour));
		return 1;
	}
	memset(&tour, 0, sizeof(tour));
	lead.asked = 1;
	tour.seconds = seconds;
	snprintf(text, size, "tour, a step every %d s", seconds);
	return 1;
}

/* the player moved to a point, or beside it */
static boolean tour_move(long player_index, real_point3d const *to)
{
	int at;

	for (at = 0; at < 17; at++)
	{
		real_point3d there = *to;

		if (at)
		{
			there.x += (at > 8 ? 2.0f : 1.0f) * (real)cos((real)at * 0.7853982f);
			there.y += (at > 8 ? 2.0f : 1.0f) * (real)sin((real)at * 0.7853982f);
		}
		if (player_teleport(player_index, NONE, &there))
			return TRUE;
	}
	return FALSE;
}

/* what holds the level at a point: its enemies killed, the switches beside it pressed */
static void tour_push(real_point3d const *at)
{
	static long foes[HINT_FOES_MOST];
	long count = ae_companion_foes(foes, HINT_FOES_MOST), index;
	struct object_iterator iterator;
	struct device_datum *device;

	for (index = 0; index < count; index++)
		unit_kill(foes[index]);
	object_iterator_new(&iterator, _object_mask_control, 0);
	while ((device = (struct device_datum *)object_iterator_next(&iterator)) != NULL)
	{
		real_point3d there;

		object_get_origin(iterator.index, &there);
		if (distance(&there, at) < 8.0f && device->device.position_group_index != NONE)
			device_group_set_desired_value(device->device.position_group_index,
				device_group_get_value(device->device.position_group_index) > 0.5f ? 0.0f : 1.0f);
	}
}

/* the switches the scripts wait for, pressed wherever they are */
static void tour_switches(void)
{
	int at;

	for (at = 0; at < found.count; at++)
	{
		if (found.places[at].kind == AE_HINT_TARGET_GROUP && !found.candidates[at].negated && tour.tries % 10 == 5)
			device_group_set_desired_value((short)found.places[at].index, 1.0f);
	}
}

/* the player put at a candidate with a floor; into a section change by force (player_teleport keeps out of them) */
static void tour_go(long unit_index, short local, int at)
{
	if ((HINT_WITHOUT_SCRIPTS & (1u << found.candidates[at].source)) || !found.candidates[at].floor)
		return;
	if (found.candidates[at].source == AE_HINT_SOURCE_EXIT)
	{
		real_point3d there = found.places[at].at;

		there.z += 0.1f;
		object_set_position(unit_index, &there, NULL, NULL);
	}
	else
		tour_move(local_player_get_player_index(local), &found.places[at].at);
}

static void tour_step(void)
{
	static real_point3d points[HINT_POINTS_MOST];
	struct player_datum *player;
	real_point3d position, point;
	short local;
	int guide, goal, count = 0, at;

	player = hint_player(&local, &position);
	if (!player || cinematic_in_progress())
		return;
	guide = ae_hint_guide_next(-1, player->team_index, &point);
	if (guide >= 0 && (!tour.seen || distance(&point, &tour.point) > 0.5f))
	{
		static char const *const by_names[HINT_BY] = { "scripts", "file", "both" };
		static unsigned int const without[HINT_BY] = { HINT_WITHOUT_SCRIPTS,
			~(1u << AE_HINT_SOURCE_FILE), 1u << AE_HINT_SOURCE_GUIDE };
		real to_point;
		int floor, by, map;

		if (!hint_find())
		{
			tour_move(local_player_get_player_index(local), &point);
			return;
		}
		tour.seen++;
		tour.tries = 0;
		tour.point = point;
		to_point = ae_bots_walk_length(HINT_MAP_PLAYER, &point, NULL, &floor);
		map = ae_bots_walk_map(HINT_MAP_POINT, &point, FALSE);
		for (by = 0; by < HINT_BY; by++)
		{
			char const *verdict = "NONE";
			real between = -1.0f;

			goal = ae_hint_choose(found.candidates, found.count, without[by]);
			if (map && goal >= 0)
				between = ae_bots_walk_length(HINT_MAP_POINT, &found.places[goal].at, NULL, &floor);
			if (to_point >= 0.0f && to_point < 3.0f)
				verdict = "THERE";
			else if (goal < 0)
				tour.none[by]++;
			else if (distance(&found.places[goal].at, &point) < 3.0f)
			{
				verdict = "RIGHT";
				tour.right[by]++;
			}
			else if (to_point < 0.0f || between < 0.0f)
				verdict = "UNKNOWN";
			else if (ae_hint_right_way(found.candidates[goal].walk, to_point, between))
			{
				verdict = "RIGHT";
				tour.right[by]++;
			}
			else
			{
				verdict = "WRONG";
				tour.wrong[by]++;
			}
			platform_log("hint tour %s: %d %s: player %.1f %.1f %.1f, guide point %.1f %.1f %.1f walk %.1f, goal %s %s #%ld walk %.1f, "
				"between %.1f, apart %.1f", by_names[by], tour.seen, verdict, position.x, position.y, position.z, point.x, point.y,
				point.z, to_point, goal < 0 ? "-" : ae_hint_source_name(found.candidates[goal].source),
				goal < 0 ? "-" : place_name(&found.places[goal]), goal < 0 ? -1L : found.places[goal].index,
				goal < 0 ? -1.0f : found.candidates[goal].walk, between, goal < 0 ? -1.0f : distance(&found.places[goal].at, &point));
		}
		/* (the way there counts as walked) */
		if (map)
		{
			count = ae_bots_walk_points(HINT_MAP_POINT, &position, points, HINT_POINTS_MOST);
			for (at = 0; at < count; at++)
				trail_add(&points[at]);
		}
		log_candidates(ae_hint_choose(found.candidates, found.count, without[HINT_BY_SCRIPTS]));
		if (!tour_move(local_player_get_player_index(local), &point))
			platform_log("hint tour: no room at the guide point");
		return;
	}
	/* (none, or the same one still: what holds the level done, then the goal found, the guide point and the places its
	scripts wait at each tried in turn) */
	tour.tries++;
	tour_push(&position);
	if (!hint_find())
	{
		/* (fallen off the level, or in the air: back to where it was) */
		if (!tour_move(local_player_get_player_index(local), tour.seen ? &tour.point : &trail.points[0]) && guide >= 0)
			tour_move(local_player_get_player_index(local), &point);
		return;
	}
	tour_switches();
	/* (the file's point, the list's last, is not one of the places tried) */
	count = found.count;
	if (count && found.candidates[count - 1].source == AE_HINT_SOURCE_FILE)
		count--;
	at = -1;
	if (tour.tries % 3 == 1)
		at = ae_hint_choose(found.candidates, found.count, HINT_WITHOUT_SCRIPTS);
	if (at < 0 && tour.tries % 3 != 0 && count)
		at = tour.tries % count;
	if (at >= 0)
		tour_go(player->unit_index, local, at);
	else if (guide >= 0)
		tour_move(local_player_get_player_index(local), &point);
	if (tour.tries % 40 == 0)
	{
		platform_log("hint tour: held %d steps after guide point %d, player %.1f %.1f %.1f, %s", tour.tries, tour.seen, position.x,
			position.y, position.z, guide >= 0 ? "its point still on" : "no guide point on");
		log_candidates(found.count ? ae_hint_choose(found.candidates, found.count, HINT_WITHOUT_SCRIPTS) : -1);
	}
}

void ae_hint_tick(void)
{
	long now = game_time_get();
	real_point3d at;
	short local;

	if (game_engine_running())
		return;
	/* (off, and DEV MODE has asked nothing: no scan, no file read, no clock) */
	if (!lead.asked && !config_boolean("game.companions_hints"))
	{
		lead.running = 0;
		return;
	}
	/* (another level, or the same one started again; a revert is ae_hint_reverted's) */
	if (!lead.running || now < trail.time || strncmp(trail.level, cache_file_loaded_map_name(), sizeof(trail.level) - 1))
	{
		memset(&trail, 0, sizeof(trail));
		snprintf(trail.level, sizeof(trail.level), "%s", cache_file_loaded_map_name());
		trail.scenario = global_scenario_index;
		trail.time = now;
		ae_hint_clock_reset(&lead.clock, now);
		lead.running = 1;
		lead.slot = NONE;
		lead.said = now;
		lead.spoke = lead.looked = lead.checkpoint = lead.reverted = lead.foe_count = 0;
	}
	if (now >= trail.time + TICKS_PER_SECOND / 2)
	{
		trail.time = now;
		if (global_structure_bsp_index >= 0 && global_structure_bsp_index < 32)
			trail.sections |= 1UL << global_structure_bsp_index;
		waits_look(now);
		/* (a tour's tries at places say nothing of where a player has been) */
		if (!(tour.seconds && tour.tries) && hint_player(&local, &at))
			trail_add(&at);
		/* (the tour moves the player about: no lead with it) */
		if (!tour.seconds)
			lead_run(now);
	}
	if (tour.seconds && (now >= tour.next_time || now + tour.seconds * TICKS_PER_SECOND < tour.next_time))
	{
		game_time_set_speed(HINT_TOUR_SPEED);
		tour.next_time = now + tour.seconds * TICKS_PER_SECOND;
		tour_step();
	}
}
