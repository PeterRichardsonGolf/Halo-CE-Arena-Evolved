/*
AE_BOTS_FALLS_RULES.C

Arena Evolved: the bots' deaths by their own hand (ae_bots_falls_rules.h).
*/

#include <math.h>
#include <stddef.h>
#include "ae_bots_falls_rules.h"
#include "ae_bots_combat_rules.h"

#define AE_BOTS_FALLS_PI 3.14159265f

static char const *const ae_bots_death_cause_names[AE_BOTS_DEATH_CAUSES] =
{
	"other", "player", "fall", "pit", "barrier", "own_grenade", "own_explosive", "self"
};

char const *ae_bots_death_cause_name(int cause)
{
	if (cause < 0 || cause >= AE_BOTS_DEATH_CAUSES)
		return "other";
	return ae_bots_death_cause_names[cause];
}

static char ae_bots_falls_lower(char c)
{
	return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

/* whether a tag name holds a word (ignoring case) */
static int ae_bots_falls_has(char const *name, char const *word)
{
	char const *start;

	if (!name)
		return 0;
	for (start = name; *start; start++)
	{
		char const *a = start, *b = word;

		while (*a && *b && ae_bots_falls_lower(*a) == *b)
		{
			a++;
			b++;
		}
		if (!*b)
			return 1;
	}
	return 0;
}

/* the last part of a tag name (after its last backslash) */
static char const *ae_bots_falls_leaf(char const *name)
{
	char const *leaf = name, *c;

	for (c = name; *c; c++)
	{
		if (*c == '\\' || *c == '/')
			leaf = c + 1;
	}
	return leaf;
}

int ae_bots_death_cause(int known, char const *damage_name, int owner_self, int owner_none, int kill_instantly,
	int riding)
{
	if (!known)
		return AE_BOTS_DEATH_OTHER;
	/* (a rider dies with its vehicle, an act of god too: not the map's kill) */
	if (riding && !owner_self && owner_none)
		return AE_BOTS_DEATH_OTHER;
	if (owner_self)
	{
		if (ae_bots_falls_has(damage_name, "grenade"))
			return AE_BOTS_DEATH_OWN_GRENADE;
		if (ae_bots_falls_has(damage_name, "explosion") || ae_bots_falls_has(damage_name, "rocket") ||
			ae_bots_falls_has(damage_name, "plasma_cannon") || ae_bots_falls_has(damage_name, "fuel rod"))
		{
			return AE_BOTS_DEATH_OWN_EXPLOSIVE;
		}
		return AE_BOTS_DEATH_SELF;
	}
	if (!owner_none)
		return AE_BOTS_DEATH_PLAYER;
	/* (unit_kill: the globals' falling damage, at once, no owner) */
	if (kill_instantly)
		return AE_BOTS_DEATH_BARRIER;
	if (damage_name)
	{
		char const *leaf = ae_bots_falls_leaf(damage_name);

		if (ae_bots_falls_has(leaf, "distance"))
			return AE_BOTS_DEATH_PIT;
		if (ae_bots_falls_has(leaf, "falling"))
			return AE_BOTS_DEATH_FALL;
	}
	return AE_BOTS_DEATH_OTHER;
}

float ae_bots_edge_lookahead(int level)
{
	switch (level)
	{
	case AE_BOTS_LEVEL_RECRUIT: return 0.7f;
	case AE_BOTS_LEVEL_EASY: return 0.8f;
	case AE_BOTS_LEVEL_NORMAL: return 1.0f;
	case AE_BOTS_LEVEL_HEROIC: return 1.2f;
	case AE_BOTS_LEVEL_ELITE: return 1.3f;
	default: return 1.4f;
	}
}

float ae_bots_edge_attention(int level, int fighting)
{
	if (!fighting)
		return 1.0f;
	switch (level)
	{
	case AE_BOTS_LEVEL_RECRUIT: return 0.8f;
	case AE_BOTS_LEVEL_EASY: return 0.85f;
	default: return 1.0f;
	}
}

float ae_bots_edge_lethal_distance(int no_falling_damage, float maximum_distance, float full_damage_distance)
{
	float lethal = maximum_distance > 0.5f && maximum_distance < 100.0f ? maximum_distance : 15.0f;

	if (!no_falling_damage && full_damage_distance > 0.5f && full_damage_distance < lethal)
		lethal = full_damage_distance;
	return lethal;
}

int ae_bots_edge_lethal(int floor_found, float drop, float lethal_distance)
{
	return !floor_found || drop >= lethal_distance * 0.9f;
}

int ae_bots_edge_floor_slides(float normal_k, int walkable)
{
	if (normal_k >= AE_BOTS_EDGE_SLIDE_STEEP)
		return 0;
	return !(walkable && normal_k >= AE_BOTS_EDGE_WALKABLE_STEEP);
}

int ae_bots_edge_drop_allowed(float drop, float target_below, float heading_cosine)
{
	return drop > 0.0f && drop <= AE_BOTS_EDGE_SMALL_DROP && target_below >= AE_BOTS_EDGE_TARGET_BELOW &&
		heading_cosine >= 0.5f;
}

float ae_bots_edge_turn(int attempt, int side, int walking)
{
	static float const fight[AE_BOTS_EDGE_TURNS] = { 2.0f, -2.0f, 1.0f, -1.0f, 3.0f, -3.0f, 4.0f };
	static float const walk[AE_BOTS_EDGE_TURNS] = { 4.0f, 3.0f, -3.0f, 2.0f, -2.0f, 1.0f, -1.0f };

	if (attempt < 0 || attempt >= AE_BOTS_EDGE_TURNS)
		return 0.0f;
	return (walking ? walk : fight)[attempt] * (side < 0 ? -1.0f : 1.0f) * AE_BOTS_FALLS_PI * 0.25f;
}

int ae_bots_grenade_flee(int level, int own, float distance)
{
	if (!own || level < AE_BOTS_LEVEL_EASY || level >= AE_BOTS_LEVELS)
		return 0;
	return distance < AE_BOTS_GRENADE_DANGER;
}

int ae_bots_grenade_judge(int level, float roll)
{
	if (level <= AE_BOTS_LEVEL_RECRUIT || level >= AE_BOTS_LEVELS)
		return 0;
	return roll < ae_bots_dodge_chance(level);
}

int ae_bots_grenade_flee_other(int level, float noticed_seconds, int judged_flee, float distance)
{
	if (!judged_flee || level <= AE_BOTS_LEVEL_RECRUIT || level >= AE_BOTS_LEVELS)
		return 0;
	return noticed_seconds >= ae_bots_dodge_reaction(level) && distance < AE_BOTS_GRENADE_DANGER;
}

float ae_bots_explosive_nearest(int level)
{
	if (level < AE_BOTS_LEVEL_NORMAL)
		return 0.0f;
	if (level == AE_BOTS_LEVEL_NORMAL)
		return 4.0f;
	if (level == AE_BOTS_LEVEL_HEROIC)
		return 3.5f;
	if (level == AE_BOTS_LEVEL_ELITE)
		return 3.25f;
	return 3.0f;
}

int ae_bots_explosive_fire_safe(int level, float wall_distance, float target_distance)
{
	float nearest = ae_bots_explosive_nearest(level);

	return wall_distance >= nearest && target_distance >= nearest;
}

int ae_bots_grenade_throw_safe(float wall_distance, float target_distance)
{
	if (wall_distance < AE_BOTS_GRENADE_WALL || target_distance < AE_BOTS_GRENADE_BLAST)
		return 0;
	return !(wall_distance < AE_BOTS_GRENADE_SHORT && wall_distance < target_distance - AE_BOTS_GRENADE_SHORT_MARGIN);
}

float ae_bots_dodge_reaction(int level)
{
	static float const seconds[] = { 99.0f, 0.60f, 0.45f, 0.35f, 0.31f, 0.28f, 0.22f };

	return seconds[level < 0 ? 0 : level > 6 ? 6 : level];
}

float ae_bots_dodge_chance(int level)
{
	static float const chance[] = { 0.0f, 0.25f, 0.45f, 0.65f, 0.725f, 0.80f, 0.90f };

	return chance[level < 0 ? 0 : level > 6 ? 6 : level];
}

float ae_bots_dodge_reroll_chance(int level)
{
	return ae_bots_dodge_chance(level) * 0.5f;
}

int ae_bots_dodge_reroll_due(int vehicle, int judged_dodge, long now, long last_roll_tick)
{
	return vehicle && !judged_dodge && (now - last_roll_tick >= AE_BOTS_DODGE_REROLL_TICKS || now < last_roll_tick);
}

int ae_bots_tactical_move_allowed(int dodging, long now, long unstick_until_tick, long free_until_tick)
{
	return !dodging && now >= unstick_until_tick && now >= free_until_tick;
}

float ae_bots_edge_hurt_lethal_distance(float lethal_distance, int no_falling_damage, float lower_distance,
	float upper_distance, float body)
{
	double root;
	float drop;

	if (no_falling_damage || !(lower_distance > 0.1f && upper_distance > lower_distance) || !(body < 1.0f))
		return lethal_distance;
	if (!(body > 0.0f))
		body = 0.0f;
	root = sqrt((double)lower_distance) + (double)body * (sqrt((double)upper_distance) - sqrt((double)lower_distance));
	drop = (float)(root * root);
	return drop < lethal_distance ? drop : lethal_distance;
}

int ae_bots_edge_ring_forward(int point)
{
	return point == 0 || point == 1 || point == AE_BOTS_EDGE_RING_POINTS - 1;
}

int ae_bots_edge_ring_lethal(int lethal_points, int forward_lethal)
{
	return forward_lethal || lethal_points >= AE_BOTS_EDGE_RING_MOST;
}

int ae_bots_edge_link_step_checked(float heading_cosine)
{
	return heading_cosine < AE_BOTS_EDGE_LINK_ALONG;
}

int ae_bots_edge_volume_heights(float feet_z, float floor_z, float *heights, int maximum)
{
	float height = floor_z + AE_BOTS_EDGE_VOLUME_MIDDLE, top = feet_z + AE_BOTS_EDGE_VOLUME_MIDDLE;
	int count = 0;

	if (maximum <= 0)
		return 0;
	heights[count++] = height;
	for (height += AE_BOTS_EDGE_VOLUME_STEP; height < top && count < maximum; height += AE_BOTS_EDGE_VOLUME_STEP)
		heights[count++] = height;
	return count;
}

int ae_bots_kill_ground_deadly(ae_bots_kill_inside inside, void *ctx, float const *feet)
{
	float point[3];

	if (!inside || !feet)
		return 0;
	point[0] = feet[0];
	point[1] = feet[1];
	point[2] = feet[2] + AE_BOTS_KILL_MIDDLE;
	return inside(ctx, point) ? 1 : 0;
}

/* a ground point in a deadly volume, or with one AE_BOTS_KILL_LEDGE under it */
static int ae_bots_kill_ground_ledge(ae_bots_kill_inside inside, void *ctx, float const *feet)
{
	float under[3];

	if (ae_bots_kill_ground_deadly(inside, ctx, feet))
		return 1;
	under[0] = feet[0];
	under[1] = feet[1];
	under[2] = feet[2] - AE_BOTS_KILL_LEDGE;
	return ae_bots_kill_ground_deadly(inside, ctx, under);
}

int ae_bots_kill_surface_deadly(ae_bots_kill_inside inside, void *ctx, float const *middle, float const *corners, int count)
{
	int corner;

	if (middle && ae_bots_kill_ground_ledge(inside, ctx, middle))
		return 1;
	for (corner = 0; corners && corner < count; corner++)
	{
		if (ae_bots_kill_ground_ledge(inside, ctx, corners + corner * 3))
			return 1;
	}
	return 0;
}

int ae_bots_kill_way_deadly(ae_bots_kill_inside inside, void *ctx, float const *a, float const *b)
{
	float dx, dy, dz, length;
	int steps, step;

	if (!inside || !a || !b)
		return 0;
	dx = b[0] - a[0];
	dy = b[1] - a[1];
	dz = b[2] - a[2];
	length = (float)sqrt((double)(dx * dx + dy * dy + dz * dz));
	steps = (int)(length / AE_BOTS_KILL_STEP) + 1;
	for (step = 0; step <= steps; step++)
	{
		float share = (float)step / (float)steps, point[3];

		point[0] = a[0] + dx * share;
		point[1] = a[1] + dy * share;
		point[2] = a[2] + dz * share + AE_BOTS_KILL_MIDDLE;
		if (inside(ctx, point))
			return 1;
	}
	return 0;
}

static int ae_bots_kill_way_clear(ae_bots_kill_ahead ahead, void *ctx, float direction, float reach)
{
	return !ahead(ctx, direction, reach * 0.5f) && !ahead(ctx, direction, reach);
}

int ae_bots_kill_fight_move(ae_bots_kill_ahead ahead, void *ctx, float direction, float stride, int may_mirror)
{
	float reach = stride + AE_BOTS_KILL_STRIDE_MARGIN;

	if (!ahead)
		return AE_BOTS_KILL_KEEP;
	if (ae_bots_kill_way_clear(ahead, ctx, direction, reach))
		return AE_BOTS_KILL_KEEP;
	if (may_mirror && ae_bots_kill_way_clear(ahead, ctx, direction + AE_BOTS_FALLS_PI, reach))
		return AE_BOTS_KILL_MIRROR;
	return AE_BOTS_KILL_HOLD;
}

static int ae_bots_falls_same_name(char const *a, char const *b)
{
	for (; *a && *b; a++, b++)
	{
		if (ae_bots_falls_lower(*a) != ae_bots_falls_lower(*b))
			return 0;
	}
	return *a == *b;
}

int ae_bots_falls_scripted_kill_volume(char const *scenario_path, char const *volume_name)
{
	char const *name = scenario_path, *at;

	if (!scenario_path || !volume_name)
		return 0;
	for (at = scenario_path; *at; at++)
	{
		if (*at == '\\' || *at == '/')
			name = at + 1;
	}
	return ae_bots_falls_same_name(name, "fractured_peak") && ae_bots_falls_same_name(volume_name, "kenneth");
}

int ae_bots_falls_volume_kill_counts(int first, long since_last_ticks)
{
	return first || since_last_ticks >= AE_BOTS_FALLS_VOLUME_KILL_APART;
}

int ae_bots_falls_volume_victim_new(long const *victims, int count, long victim)
{
	int index;

	for (index = 0; victims && index < count; index++)
	{
		if (victims[index] == victim)
			return 0;
	}
	return 1;
}

int ae_bots_falls_volume_learn(int owner_none, int kill_instantly, int others_alive_inside, int riding, int kills)
{
	return owner_none && kill_instantly && !others_alive_inside && !riding && kills >= AE_BOTS_FALLS_VOLUME_KILLS;
}

int ae_bots_falls_volume_cleared(long alive_inside_ticks)
{
	return alive_inside_ticks >= AE_BOTS_FALLS_VOLUME_ALIVE_TICKS;
}

float ae_bots_edge_keep_level_lethal(float lethal_distance, int carrying)
{
	if (carrying)
		return lethal_distance;
	return lethal_distance < AE_BOTS_EDGE_KEEP_LEVEL_DROP ? lethal_distance : AE_BOTS_EDGE_KEEP_LEVEL_DROP;
}
