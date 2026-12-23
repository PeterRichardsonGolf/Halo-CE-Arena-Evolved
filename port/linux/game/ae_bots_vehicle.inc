/*
AE_BOTS_VEHICLE.INC

Included by ae_bots_lan.inc, so at the end of bots.c (ae_bots_vehicle.h): the
bots' vehicles with bots.c's own brain, its static functions and state
unchanged. Its AE hook lines call in:

- bots_bot_update, after the tick's position: ae_bots_vehicle_origin, a
  rider's place in the world (bots.c reads the object's position, which for a
  rider is its place in the vehicle's frame).
- bots_bot_update, after the tick's weapon: ae_bots_vehicle_weapon, a gunner's
  weapon is the vehicle's (the chain gun's bursts, reach and projectile speed
  for bots.c's fight).
- bots_bot_look, a target seen: where it is, a rider too.
- bots_choose_goal, first: ae_bots_vehicle_goal, the seat's entrance while
  the bot goes for one (bots.c walks it there).
- bots_bot_update, after the objective's walk: ae_bots_vehicle_move. On foot:
  the seat to go for (looked for once a second, from the pure rules), the last
  steps to its entrance and the action button there, once the game offers
  that seat (players.c offers the seat whose entrance is nearest). In a seat:
  the gunner's look about, the rules' leave (the action button again), and the
  driving spike.

Everything a bot decides comes from the tick's game state and its own random
numbers (bots_random), as bots.c's rule is.
*/

#include "units/unit_definitions.h"
#include "units/vehicles.h"
#include "game/game_allegiance.h"
#include "ae_bots_vehicle.h"
#include "ae_bots_combat_rules.h"
#include "ae_bot_nav.h"

/* a bot on foot looks for a seat once a second */
#define AE_BOTS_VEHICLE_LOOK_TICKS TICKS_PER_SECOND
/* a seat not reached in this long is given up; one not boarded this long after coming near */
#define AE_BOTS_VEHICLE_GO_TICKS (12 * TICKS_PER_SECOND)
#define AE_BOTS_VEHICLE_BOARD_TICKS (4 * TICKS_PER_SECOND)
/* this near the seat's entrance: straight at it; this near: standing, the action button (players.c offers a seat
whose entrance is within 1 of the unit's centre) */
#define AE_BOTS_VEHICLE_APPROACH 2.5f
#define AE_BOTS_VEHICLE_AT_ENTRANCE 0.6f
/* a vehicle it left (or did not get into) is left alone this long; one it left for standing with no driver, or
parked, longer (a bot walking past a parked Warthog took its gun again and again: box games on Sidewinder) */
#define AE_BOTS_VEHICLE_LEFT_TICKS (6 * TICKS_PER_SECOND)
/* LOADING UP: a call (a honk, a bot's human at the wheel) reaches this far; in a fight, this near the seat it walks straight at it; a
bot called stays called this long, a flag's defender too */
#define AE_BOTS_VEHICLE_CALL_REACH 30.0f
#define AE_BOTS_VEHICLE_FIGHT_STRAIGHT 15.0f
#define AE_BOTS_VEHICLE_CALLED_TICKS (30 * TICKS_PER_SECOND)
#define AE_BOTS_VEHICLE_LEFT_IDLE_TICKS (30 * TICKS_PER_SECOND)
/* upright while its up vector's height is above this (about 66 degrees of tilt) */
#define AE_BOTS_VEHICLE_UPRIGHT 0.4f
/* the fight's confidence (ae_bots_combat_rules' scale: 0.5 even) over which the bot is winning */
#define AE_BOTS_VEHICLE_WINNING 0.6f
/* the driving spike: a waypoint this near is passed; a new path every this long; the most it backs off before it
gives up; how long it waits for a teammate bot on its way to the gunner seat */
#define AE_BOTS_VEHICLE_WAYPOINT_REACHED 2.5f
#define AE_BOTS_VEHICLE_DRIVE_PATH_TICKS (3 * TICKS_PER_SECOND)
#define AE_BOTS_VEHICLE_REVERSES 4
/* backing-off from something again within this long of the last is the same trouble */
#define AE_BOTS_VEHICLE_WEDGE_RUN_TICKS (20 * TICKS_PER_SECOND)
/* a rider's hull nearly gone (the body's fraction); an enemy on foot this near: a rider fights it on foot */
#define AE_BOTS_VEHICLE_DYING_BODY 0.2f
#define AE_BOTS_VEHICLE_FOE_NEAR 14.0f
#define AE_BOTS_VEHICLE_WAIT_TICKS (10 * TICKS_PER_SECOND)

struct ae_bots_vehicle_bot
{
	/* (a Scorpion's driver) the cannon's next press */
	long tank_press_tick;
	long player_index;
	long unit_index;
	/* the seat it goes for (vehicle NONE: none) */
	long target_vehicle_index;
	short target_seat_index;
	short target_seat;
	long target_tick;
	long order_tick;
	long called_tick;
	long near_tick;
	long next_look_tick;
	/* the tick the action button was last held (a press is one tick held, then let go) */
	long press_tick;
	/* the seat it rides (vehicle NONE: on foot) */
	long vehicle_index;
	short seat_index;
	short seat;
	int vehicle_class;
	long seated_tick;
	/* the last tick it had a driver, the vehicle moved, it fought; ticks going away from its goal */
	long driver_tick;
	/* (the UT spike's run-over charge: the last tick it charged) */
	long charge_tick;
	/* (the UT spike: the open ground a vehicle stops at for an indoor goal, the goal it is for) */
	boolean parking_valid;
	real_point3d parking_for;
	long parking_index;
	/* (the UT spike: the last waypoint checked for room, and whether it had it) */
	real_point3d checked_waypoint;
	boolean checked_open;
	long active_tick;
	long fight_tick;
	long away_ticks;
	/* ticks the vehicle has been tipped over past upright (a Ghost banks hard in a turn: a second of it is a flip) */
	long tipped_ticks;
	int leaving;
	long kills;
	/* the vehicle it left (or did not get into), left alone until then */
	long left_vehicle_index;
	long left_until_tick;
	/* driving: the path's age, ticks stalled, backing off until, times backed off, waiting until */
	long drive_path_tick;
	long stall_ticks;
	long reverse_until_tick;
	short reverses;
	long wait_until_tick;
	/* A DRIVER FETCHES A GUNNER: the tick it stopped for one (0: not stopped), and no stop for one again until */
	long fetch_since_tick;
	long fetch_rest_tick;
	/* CREW WAIT: the tick the present stop for crew began (the gunner and rider waits together), 0: not stopped for crew */
	long crew_stop_tick;
	/* Slayer's driver: the roaming place it drives to, kept until there */
	boolean drive_goal_valid;
	real_point3d drive_goal;
	long drive_goal_surface_index;
	long drive_goal_tick;
	/* look-ahead probes (every other tick): the clear way straight ahead, 35 degrees left and right; the speed before,
	for a hit's sudden stop */
	long probe_tick;
	real probe_ahead, probe_left, probe_right;
	real last_forward_speed;
	long crash_tick;
	long crashes, wedges;
	/* wedges (backing off from something) lately: when the last was, how many in a row (early or stalled), the side the next
	backs round (alternating) */
	long wedge_tick;
	short wedge_run;
	short wedge_side;
	/* ticks stuck in a row (the throttle open, the vehicle still: ae_bots_drive_stuck), for ev=drive_stuck */
	long stuck_run_ticks;
};

/* by team: the vehicles it gave up as stuck (ae_bots_vehicle_rules.h, A TEAM'S DUD VEHICLES) */
static struct ae_bots_vehicle_duds ae_bots_vehicle_duds[2];

static struct ae_bots_vehicle_bot ae_bots_vehicle_bots[BOTS_BRAINS];

/* (ae_bots_ut.inc, included after the falls guard) */
static boolean ae_bots_ut_charge(struct bots_bot *bot, struct bots_tick *tick, struct ae_bots_vehicle_bot *state,
	struct object_datum *vehicle, real heading, real_point3d *waypoint);
static void ae_bots_ut_gunner(struct bots_bot *bot, struct bots_tick *tick, struct ae_bots_vehicle_bot *state);
static boolean ae_bots_ut_spare(struct bots_bot *bot, struct bots_tick *tick, struct object_datum *vehicle,
	real_point3d *waypoint);
static boolean ae_bots_ut_wait_riders(struct bots_bot *bot, struct bots_tick *tick, struct ae_bots_vehicle_bot *state,
	struct object_datum *vehicle);
/* (1.0 rc2, ae_bots_ut.inc) the coming teammate ae_bots_ut_wait_riders found was a human */
static boolean ae_ut_rider_human;
static boolean ae_bots_ut_waits_for_hail(long bot_index);
static void ae_bots_ut_crew_rest(long bot_index, long now);
static boolean ae_bots_ut_give_seat(struct bots_bot *bot, struct bots_tick *tick, long vehicle_index, short seat_index);
static void ae_bots_ut_traction(struct object_datum *vehicle, real heading, real *throttle, real *steer);
static void ae_bots_ut_wall_margin(struct bots_bot *bot, struct object_datum *vehicle, long vehicle_index, real heading,
	real_point3d *waypoint);
static boolean ae_bots_ut_on(void);
static boolean ae_bots_vehicle_avoid_on(void);
static boolean ae_bots_vehicle_parking(struct ae_bots_vehicle_bot *state, real_point3d const *goal, real_point3d *stop,
	long *surface_index);
static boolean ae_bots_vehicle_open_ground(real_point3d const *point, boolean goal);
static void ae_bots_ut_slot(struct bots_bot *bot, long bot_index);
static void ae_bots_ut_flipped(struct bots_bot *bot, long vehicle_index, long now);
static boolean ae_bots_ut_flip_goal(struct bots_bot *bot, real_point3d const *position);
static boolean ae_bots_ut_flip_move(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct ae_bots_vehicle_bot *state);


static long ae_bots_vehicle_index(struct bots_bot *bot)
{
	return (long)(bot - bots_globals.bots);
}

static struct object_datum *ae_bots_vehicle_get(long vehicle_index)
{
	return vehicle_index == NONE ? NULL :
		(struct object_datum *)object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle);
}

static real ae_bots_vehicle_speed(struct object_datum *vehicle)
{
	real_vector3d const *v = &vehicle->object.translational_velocity;

	return (real)sqrt(v->i * v->i + v->j * v->j + v->k * v->k) * TICKS_PER_SECOND;
}

static boolean ae_bots_vehicle_upright(struct object_datum *vehicle)
{
	return vehicle->object.up.k > AE_BOTS_VEHICLE_UPRIGHT;
}

static boolean ae_bots_vehicle_alive(struct object_datum *vehicle)
{
	return !TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit);
}

/* the hull's fraction left. A stock vehicle has no health of its own: its maximum is 0 and its body_vitality 0 until the AE
vehicle rule (ae_vehicle_death.c) gives it health at its first damage, so 0 with no maximum is an untouched hull, not a dying
one (box log 11-05: every undamaged vehicle read 0.000: a rider 'about to die' in a whole hull, every seat refused) */
static real ae_bots_vehicle_hull(struct object_datum const *vehicle)
{
	return vehicle->object.maximum_body_vitality > 0.0f ? vehicle->object.body_vitality : 1.0f;
}

/* the 2d distance from a point to the segment a..b */
static real ae_bots_vehicle_segment_distance(real_point3d const *point, real_point3d const *a, real_point3d const *b)
{
	real dx = b->x - a->x, dy = b->y - a->y;
	real length = dx * dx + dy * dy;
	real t = length > 0.0001f ? ((point->x - a->x) * dx + (point->y - a->y) * dy) / length : 0.0f;
	real_point3d nearest;

	t = PIN(t, 0.0f, 1.0f);
	nearest.x = a->x + dx * t;
	nearest.y = a->y + dy * t;
	nearest.z = 0.0f;
	{
		real ex = point->x - nearest.x, ey = point->y - nearest.y;

		return (real)sqrt(ex * ex + ey * ey);
	}
}

static struct ae_bots_vehicle_bot *ae_bots_vehicle_state(struct bots_bot *bot, long bot_index)
{
	struct ae_bots_vehicle_bot *state = &ae_bots_vehicle_bots[bot_index];

	if (state->player_index != bot->player_index || state->unit_index != bot->unit_index)
	{
		/* (died riding: said, its ride over) */
		if (state->player_index == bot->player_index && state->vehicle_index != NONE)
		{
			platform_log("bots: bot %ld died in the %s after %.1f s", bot_index + 1,
				ae_bots_vehicle_class_name(state->vehicle_class),
				(real)(game_time_get() - state->seated_tick) / TICKS_PER_SECOND);
		}
		csmemset(state, 0, sizeof(*state));
		state->player_index = bot->player_index;
		state->unit_index = bot->unit_index;
		state->target_vehicle_index = NONE;
		state->vehicle_index = NONE;
		state->left_vehicle_index = NONE;
		state->press_tick = NONE;
	}
	return state;
}

/* the objective's behaviour this tick (FIGHT outside the objective modes) */
static short ae_bots_vehicle_behaviour(struct bots_bot *bot, long bot_index)
{
	struct ae_bots_objective_bot const *objective = &ae_bots_objective_bots[bot_index];

	return objective->player_index == bot->player_index ? objective->behaviour : AE_BOTS_FIGHT;
}

static boolean ae_bots_vehicle_carrying(struct bots_bot *bot, long bot_index)
{
	struct ae_bots_objective_snapshot const *snapshot = ae_bots_objective_snapshot();

	return (ae_bots_objective_bots[bot_index].player_index == bot->player_index && ae_bots_objective_bots[bot_index].in_hands) ||
		(snapshot && snapshot->mode == AE_BOTS_MODE_CTF && ae_bots_objective_player_carries(snapshot, bot->player_index));
}

/* debug.bot_vehicles and the map being played: a network game's name first */
static boolean ae_bots_vehicle_drives_here(void)
{
	char const *name = main_get_multiplayer_map_name();
	struct ae_bot_nav_map const *nav = ae_bot_nav_map();

	return ae_bots_vehicle_may_drive(ae_bots_vehicle_setting(), name && name[0] ? name : main_get_map_name(),
		nav && nav->route_count > 0) != 0;
}

static boolean ae_bots_vehicle_holds_place(short behaviour)
{
	return behaviour == AE_BOTS_CTF_DEFEND || behaviour == AE_BOTS_HILL_HOLD;
}

/* a place held is left for a call */
static boolean ae_bots_vehicle_holds_now(struct ae_bots_vehicle_bot const *state, short behaviour, long now)
{
	return ae_bots_vehicle_holds_place(behaviour) &&
		!(state->called_tick > 0 && now - state->called_tick < AE_BOTS_VEHICLE_CALLED_TICKS);
}

/* whether a human drives the vehicle */
static boolean ae_bots_vehicle_human_drives(long vehicle_index)
{
	struct unit_datum *vehicle = (struct unit_datum *)ae_bots_vehicle_get(vehicle_index);
	struct data_iterator iterator;
	struct player_datum *player;

	if (!vehicle || vehicle->unit.driver_object_index == NONE)
		return FALSE;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->unit_index == vehicle->unit.driver_object_index)
			return ae_bots_team_bot_of(iterator.datum_index) == NONE;
	}
	return FALSE;
}

/* whether the bot drives the vehicle its team's flag carrier rides in (its job the escort's, ae_bots_objective.inc): it
waits for no crew, and calls no gunner, with the carrier aboard */
static boolean ae_bots_vehicle_drives_carrier(struct bots_bot const *bot, long bot_index)
{
	struct ae_bots_objective_bot const *objective = &ae_bots_objective_bots[bot_index];

	return (boolean)(objective->behaviour == AE_BOTS_ESCORT && objective->target_player_index != NONE &&
		ae_bots_objective_drives_holder(player_get(bot->player_index), objective->target_player_index));
}

/* whether a person (not a bot) rides in that vehicle in a seat other than the driver's */
static boolean ae_bots_vehicle_human_rides(long vehicle_index)
{
	struct unit_datum *vehicle = (struct unit_datum *)ae_bots_vehicle_get(vehicle_index);
	struct data_iterator iterator;
	struct player_datum *player;

	if (!vehicle)
		return FALSE;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *unit;

		if (player->unit_index == NONE || player->unit_index == vehicle->unit.driver_object_index ||
			ae_bots_team_bot_of(iterator.datum_index) != NONE)
		{
			continue;
		}
		unit = object_try_and_get_and_verify_type(player->unit_index, _object_mask_unit);
		if (unit && unit->object.parent_object_index == vehicle_index)
			return TRUE;
	}
	return FALSE;
}

/* the vehicle calling this bot: a teammate's honk, or its human at the wheel */
static long ae_bots_marks_vehicle(struct bots_bot *bot);
static boolean ae_bots_marks_ride_goal(struct bots_bot *bot, real_point3d const *position);
static boolean ae_bots_marks_riding(struct bots_bot *bot);

static long ae_bots_vehicle_called(struct bots_bot *bot, struct bots_tick *tick)
{
	long honked = ae_horn_recent(tick->unit->object.owner_team_index, &tick->position, AE_BOTS_VEHICLE_CALL_REACH);
	/* (the mark spike: a teammate's mark on a vehicle, for the bots it went to) */
	long marked = ae_bots_marks_vehicle(bot);
	long human = ae_bots_team_wingman_of(bot);
	struct player_datum const *human_player;
	long vehicle_index;

	if (honked == NONE)
		honked = marked;
	if (honked != NONE || human == NONE || (human_player = player_try_and_get(human)) == NULL || !ae_bots_team_alive(human_player))
		return honked;
	vehicle_index = object_get(human_player->unit_index)->object.parent_object_index;
	if (vehicle_index != NONE && ae_bots_vehicle_get(vehicle_index) && ae_bots_vehicle_human_drives(vehicle_index) &&
		bots_distance3d(&object_get(vehicle_index)->object.position, &tick->position) <= AE_BOTS_VEHICLE_CALL_REACH &&
		ae_bots_vehicle_speed(ae_bots_vehicle_get(vehicle_index)) <= AE_BOTS_VEHICLE_ENTER_SPEED * 2.0f)
	{
		return vehicle_index;
	}
	return NONE;
}

/* free teammates on foot nearer the vehicle than this bot */
static int ae_bots_vehicle_nearer_free(struct bots_bot *bot, long bot_index, struct bots_tick *tick, long vehicle_index)
{
	real_point3d const *at = &object_get(vehicle_index)->object.position;
	real mine = bots_distance3d(&tick->position, at);
	int count = 0;
	long index;

	for (index = 0; index < BOTS_BRAINS; index++)
	{
		struct bots_bot *mate = &bots_globals.bots[index];
		struct player_datum const *player = mate->player_index != NONE ? player_try_and_get(mate->player_index) : NULL;

		if (index == bot_index || !player || player->team_index != tick->player->team_index || !ae_bots_team_alive(player) ||
			object_get(player->unit_index)->object.parent_object_index != NONE ||
			ae_bots_vehicle_bots[index].target_vehicle_index != NONE)
		{
			continue;
		}
		if (bots_distance3d(&object_get(player->unit_index)->object.position, at) < mine)
			count++;
	}
	(void)bot;
	return count;
}

static int ae_bots_vehicle_driver(struct player_datum *player, struct unit_datum *unit, long vehicle_index);

/* (the log) who drives the vehicle */
static char const *ae_bots_vehicle_driver_name(struct bots_tick *tick, long vehicle_index)
{
	if (ae_bots_vehicle_driver(tick->player, tick->unit, vehicle_index) == AE_BOTS_DRIVER_NONE)
		return "none";
	return ae_bots_vehicle_human_drives(vehicle_index) ? "human" : "bot";
}

/* whether it is winning the fight it is in (its confidence, as the fight by level reckons it) */
static boolean ae_bots_vehicle_winning(struct bots_bot *bot, struct bots_tick *tick)
{
	struct player_datum *target = bot->target_player_index != NONE ? bots_target_player_try(bot) : NULL;
	struct object_datum *object;

	if (!tick->fighting || !target || target->unit_index == NONE)
		return FALSE;
	object = object_get(target->unit_index);
	return ae_bots_combat_confidence(tick->object->object.shield_vitality, tick->object->object.body_vitality,
		object->object.shield_vitality, object->object.body_vitality, tick->target_distance,
		bots_weapon_range(tick->weapon_index), tick->weapon_index != NONE ? bots_weapon_loaded(tick->weapon_index) : 1.0f,
		0.0f) >= AE_BOTS_VEHICLE_WINNING;
}

/* whether another bot goes for that seat */
static boolean ae_bots_vehicle_reserved(long bot_index, long vehicle_index, short seat_index)
{
	long index;

	for (index = 0; index < BOTS_BRAINS; index++)
	{
		struct ae_bots_vehicle_bot const *other = &ae_bots_vehicle_bots[index];

		if (index != bot_index && other->player_index != NONE && other->player_index == bots_globals.bots[index].player_index &&
			other->target_vehicle_index == vehicle_index && other->target_seat_index == seat_index)
		{
			return TRUE;
		}
	}
	return FALSE;
}

/* a teammate bot goes for the vehicle's gunner seat */
static boolean ae_bots_vehicle_gunner_coming(long bot_index, long vehicle_index)
{
	long index;

	for (index = 0; index < BOTS_BRAINS; index++)
	{
		struct ae_bots_vehicle_bot const *other = &ae_bots_vehicle_bots[index];

		if (index != bot_index && other->player_index != NONE && other->player_index == bots_globals.bots[index].player_index &&
			other->target_vehicle_index == vehicle_index && other->target_seat == AE_BOTS_SEAT_GUNNER)
		{
			return TRUE;
		}
	}
	return FALSE;
}

/* (1.0 rc2) the vehicle has a gunner seat and no one in it (a Warthog's chain gun; a Ghost's driver holds its gun) */
static boolean ae_bots_vehicle_gunner_seat_open(long vehicle_index)
{
	struct unit_datum *vehicle = (struct unit_datum *)ae_bots_vehicle_get(vehicle_index);
	short seat_count = vehicle ? ae_bots_vehicle_seat_count(vehicle_index) : 0, seat_index;

	if (!vehicle || vehicle->unit.gunner_object_index != NONE)
		return FALSE;
	for (seat_index = 0; seat_index < seat_count; seat_index++)
		if (ae_bots_vehicle_seat_role(vehicle_index, seat_index) == AE_BOTS_SEAT_GUNNER)
			return TRUE;
	return FALSE;
}

/* the team gave this vehicle up as stuck lately: none of its bots takes a seat in it */
static boolean ae_bots_vehicle_banned(long team, long vehicle_index, long now)
{
	return (boolean)(VALID_INDEX(team, 2) && game_engine_has_teams() &&
		ae_bots_vehicle_dud_banned(&ae_bots_vehicle_duds[team], vehicle_index, (float)now / (float)TICKS_PER_SECOND));
}

/* a driver gave the vehicle up as stuck: its team bans it */
static void ae_bots_vehicle_dud_note(struct bots_tick *tick, long vehicle_index)
{
	long team = tick->player->team_index;

	if (!game_engine_has_teams() || !VALID_INDEX(team, 2))
		return;
	ae_bots_vehicle_dud_add(&ae_bots_vehicle_duds[team], vehicle_index, (float)tick->now / (float)TICKS_PER_SECOND);
	if (ae_bots_events_on())
		platform_log("bots: ev=dud_ban team=%ld vehicle=%ld t=%ld", team, vehicle_index, tick->now);
}

/* A DRIVER FETCHES A GUNNER: how many ride the vehicle, and how far the nearest teammate on foot is from it (negative: none, or
a bot is already on its way to this vehicle) */
static int ae_bots_vehicle_riders_aboard(long vehicle_index)
{
	struct data_iterator iterator;
	struct player_datum *other;
	int count = 0;

	data_iterator_new(&iterator, player_data);
	while ((other = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *unit = other->unit_index != NONE ?
			object_try_and_get_and_verify_type(other->unit_index, _object_mask_unit) : NULL;

		count += unit && unit->object.parent_object_index == vehicle_index;
	}
	return count;
}

static float ae_bots_vehicle_gunner_mate(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct object_datum *vehicle)
{
	struct data_iterator iterator;
	struct player_datum *other;
	float best = -1.0f;
	long index;

	for (index = 0; index < BOTS_BRAINS; index++)
	{
		if (index != bot_index && ae_bots_vehicle_bots[index].target_vehicle_index == ae_bots_vehicle_bots[bot_index].vehicle_index &&
			bots_globals.bots[index].player_index != NONE)
		{
			return -1.0f;
		}
	}
	data_iterator_new(&iterator, player_data);
	while ((other = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *unit;
		float distance;

		if (iterator.datum_index == bot->player_index || other->unit_index == NONE ||
			other->team_index != tick->player->team_index || !ae_bots_team_alive(other))
		{
			continue;
		}
		unit = object_try_and_get_and_verify_type(other->unit_index, _object_mask_unit);
		if (!unit || unit->object.parent_object_index != NONE)
			continue;
		distance = (float)bots_distance2d(&unit->object.position, &vehicle->object.position);
		if (best < 0.0f || distance < best)
			best = distance;
	}
	return best;
}

/* who drives the vehicle, for the bot: no one, a teammate, an enemy */
static int ae_bots_vehicle_driver(struct player_datum *player, struct unit_datum *unit, long vehicle_index)
{
	struct unit_datum *vehicle = (struct unit_datum *)ae_bots_vehicle_get(vehicle_index);
	struct object_datum *driver;

	if (!vehicle || vehicle->unit.driver_object_index == NONE)
		return AE_BOTS_DRIVER_NONE;
	driver = (struct object_datum *)object_try_and_get_and_verify_type(vehicle->unit.driver_object_index, _object_mask_unit);
	if (!driver || driver->object.parent_object_index != vehicle_index)
		return AE_BOTS_DRIVER_NONE;
	(void)player;
	return game_team_is_enemy(unit->object.owner_team_index, driver->object.owner_team_index) ?
		AE_BOTS_DRIVER_ENEMY : AE_BOTS_DRIVER_TEAMMATE;
}

/* ---------- on foot: the seat to go for */

static void ae_bots_vehicle_drop_target(struct bots_bot *bot, struct ae_bots_vehicle_bot *state, long now);
/* (ae_bots_fireteam.inc) a squad member FOLLOW or REGROUP holds to its leader */
static boolean ae_bots_fireteam_tether_stands(struct bots_bot *bot, long bot_index, long player_index, long fireteam);

static void ae_bots_vehicle_look(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct ae_bots_vehicle_bot *state)
{
	struct ae_bots_vehicle_situation situation;
	struct object_iterator iterator;
	struct object_datum *object;
	real best_score = 0.0f;
	long best_vehicle = NONE;
	short best_seat_index = NONE, best_seat = AE_BOTS_SEAT_NONE;
	short behaviour = ae_bots_vehicle_behaviour(bot, bot_index);
	boolean goal = bot->goal_kind != _bots_goal_none;

	csmemset(&situation, 0, sizeof(situation));
	situation.fighting = tick->fighting;
	situation.winning = ae_bots_vehicle_winning(bot, tick);
	situation.carrying = ae_bots_vehicle_carrying(bot, bot_index);
	situation.holds_place = ae_bots_vehicle_holds_now(state, behaviour, tick->now);
	/* (PLAYFIGHT's bots never drive: a Warthog runs people over) */
	situation.may_drive = ae_bots_vehicle_drives_here() && !ae_bots_playfight();
	situation.goal_distance = goal ? (float)bots_distance3d(&tick->position, &bot->goal_point) : -1.0f;
	/* (in an objective mode the nearer of the walking goal and the objective: a taker fighting 6 from the enemy flag on a far roaming
	goal took the wheel and got out 1.5 s later, its goal 6 away: 'there') */
	if (behaviour != AE_BOTS_FIGHT && ae_bots_objective_bots[bot_index].target_valid)
	{
		float objective = (float)bots_distance3d(&tick->position, &ae_bots_objective_bots[bot_index].target);

		if (situation.goal_distance < 0.0f || objective < situation.goal_distance)
			situation.goal_distance = objective;
	}
	situation.roams = behaviour == AE_BOTS_FIGHT;
	/* (the horn spike: a teammate honked near by: GET IN, an open seat of that vehicle, the gunner's first) */
	{
		long honked = ae_bots_vehicle_called(bot, tick);
		short seat_count, seat_index, pick = NONE, pick_seat = AE_BOTS_SEAT_NONE;
		int open_seats = 0;
		boolean carrying = ae_bots_vehicle_carrying(bot, bot_index);
		/* (a marked vehicle is one to take: its driver's seat first, where a honk's driver is the one honking) */
		boolean may_take_wheel = honked != NONE && honked == ae_bots_marks_vehicle(bot) && situation.may_drive && !carrying;

		if (honked != NONE && state->target_vehicle_index != honked)
		{
			struct object_datum *honked_vehicle = ae_bots_vehicle_get(honked);

			/* (0.7.8, owner: "they are not coming when i say i need a ride": a teammate's own call to its vehicle, NEED A RIDE
			from a seat, outranks the low-hull avoidance; a honk alone does not) */
			seat_count = ae_bots_vehicle_banned(tick->player->team_index, honked, tick->now) ||
				(honked_vehicle && ae_bots_vehicle_avoid_on() && honked != ae_bots_marks_vehicle(bot) &&
				ae_bots_vehicle_hull_low((float)ae_bots_vehicle_hull(honked_vehicle))) ? 0 : ae_bots_vehicle_seat_count(honked);
			for (seat_index = 0; seat_index < seat_count; seat_index++)
			{
				short role = (short)ae_bots_vehicle_seat_role(honked, seat_index);
				long occupant = NONE;

				/* (the flag's carrier: the passenger seat, whoever was going for it, a trigger pull drops the flag. 0.7.8, owner
				"bots got stuck trying load warthog": a squad mate walking off held the wheel's reservation, so the called bot took
				the passenger seat, which is no ride with no one driving, and dropped it the same tick, over and over. A bot called
				by name takes the wheel over another's reservation; a passenger seat only while a teammate drives) */
				if (role == AE_BOTS_SEAT_NONE || (role == AE_BOTS_SEAT_DRIVER && !may_take_wheel) || (carrying && role != AE_BOTS_SEAT_PASSENGER) ||
					(!carrying && !(role == AE_BOTS_SEAT_DRIVER && may_take_wheel) &&
						ae_bots_vehicle_reserved(bot_index, honked, seat_index)) ||
					(role == AE_BOTS_SEAT_PASSENGER &&
						ae_bots_vehicle_driver(tick->player, tick->unit, honked) != AE_BOTS_DRIVER_TEAMMATE) ||
					!unit_can_enter_seat(tick->player->unit_index, honked, seat_index, &occupant))
				{
					continue;
				}
				open_seats++;
				if (pick == NONE || role == AE_BOTS_SEAT_DRIVER ||
					(role == AE_BOTS_SEAT_GUNNER && pick_seat != AE_BOTS_SEAT_GUNNER && pick_seat != AE_BOTS_SEAT_DRIVER))
				{
					pick = seat_index;
					pick_seat = role;
				}
			}
			/* (its human's squad and the carrier first, then the nearest) */
			/* (a bot a call picked by name (NEED A RIDE) goes, whoever is nearer) */
			if (pick != NONE && (carrying || ae_bots_team_wingman_of(bot) != NONE || honked == ae_bots_marks_vehicle(bot) ||
				ae_bots_vehicle_called_in_turn(ae_bots_vehicle_nearer_free(bot, bot_index, tick, honked), open_seats)))
			{
				/* (the wheel taken over a reservation: the bot that held it lets go of it) */
				if (pick_seat == AE_BOTS_SEAT_DRIVER && ae_bots_vehicle_reserved(bot_index, honked, pick))
				{
					long other;

					for (other = 0; other < BOTS_BRAINS; other++)
						if (other != bot_index && ae_bots_vehicle_bots[other].player_index != NONE &&
							ae_bots_vehicle_bots[other].player_index == bots_globals.bots[other].player_index &&
							ae_bots_vehicle_bots[other].target_vehicle_index == honked && ae_bots_vehicle_bots[other].target_seat_index == pick)
						{
							ae_bots_vehicle_drop_target(&bots_globals.bots[other], &ae_bots_vehicle_bots[other], tick->now);
							ae_bots_why(other, "a teammate called to that vehicle takes the wheel");
						}
				}
				state->target_vehicle_index = honked;
				state->target_seat_index = pick;
				state->target_seat = pick_seat;
				state->target_tick = tick->now;
				state->called_tick = tick->now;
				state->near_tick = NONE;
				bot->path.valid = FALSE;
				if (ae_bots_events_on())
					platform_log("bots: ev=horn_get_in bot=%ld seat %d", bot_index + 1, (int)pick);
				return;
			}
			if (honked == ae_bots_marks_vehicle(bot))
				ae_bots_why(bot_index, pick == NONE ? (carrying ? "carrying, only a passenger seat with a driver would do" : !situation.may_drive ?
					"no free seat (bots may not drive here)" : "no free seat I can take") : "a nearer teammate takes it");
		}
	}
	if (situation.holds_place || (situation.fighting && situation.winning))
		return;
	/* (0.7.8: a squad member under FOLLOW or REGROUP takes no vehicle of its own choosing, as it takes no item: only its
	leader's vehicle, a honk or a call by name seats it, above) */
	if (ae_bots_fireteam_tether_stands(bot, bot_index, bot->player_index, ae_fireteam_of_brain(bot_index)))
		return;
	object_iterator_new(&iterator, _object_mask_vehicle, 0);
	while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
	{
		int vehicle_class;
		short seat_count, seat_index;
		boolean enemy_aboard = FALSE;
		real speed;

		if (object->object.parent_object_index != NONE ||
			bots_distance3d(&object->object.position, &tick->position) > AE_BOTS_VEHICLE_NOTICE_DRIVE + 4.0f)
		{
			continue;
		}
		vehicle_class = ae_bots_vehicle_class(iterator.index);
		seat_count = ae_bots_vehicle_seat_count(iterator.index);
		speed = ae_bots_vehicle_speed(object);
		for (seat_index = 0; seat_index < seat_count && !enemy_aboard; seat_index++)
		{
			struct ae_bots_seat_offer offer;
			real_point3d entrance, seat_point;
			long occupant = NONE;
			float score;
			struct ae_bots_vehicle_situation tank_situation;

			csmemset(&offer, 0, sizeof(offer));
			offer.seat = ae_bots_vehicle_seat_role(iterator.index, seat_index);
			if (offer.seat == AE_BOTS_SEAT_NONE)
				continue;
			if (!unit_can_enter_seat(tick->player->unit_index, iterator.index, seat_index, &occupant))
			{
				/* (taken; no one in the seat yet it cannot be entered: an enemy rides it) */
				if (occupant == NONE)
					enemy_aboard = TRUE;
				continue;
			}
			if (!unit_get_seat_entrance_point(tick->player->unit_index, iterator.index, seat_index, &entrance, &seat_point, NULL))
				continue;
			offer.vehicle_class = vehicle_class;
			offer.distance = (float)bots_distance3d(&entrance, &tick->position);
			offer.off_route = goal ? (float)ae_bots_vehicle_segment_distance(&entrance, &tick->position, &bot->goal_point) : -1.0f;
			offer.detour = goal ? (float)(bots_distance3d(&tick->position, &entrance) + bots_distance3d(&entrance, &bot->goal_point) -
				bots_distance3d(&tick->position, &bot->goal_point)) : -1.0f;
			offer.speed = (float)speed;
			offer.alive = ae_bots_vehicle_alive(object);
			offer.upright = ae_bots_vehicle_upright(object);
			offer.driver = ae_bots_vehicle_driver(tick->player, tick->unit, iterator.index);
			offer.reserved = ae_bots_vehicle_reserved(bot_index, iterator.index, seat_index);
			offer.recently_left = iterator.index == state->left_vehicle_index && tick->now < state->left_until_tick;
			/* (a hull nearly gone is no ride (the leave rule's own number): a carrier boarded one and left it again 1.5 s later) */
			offer.hull_low = ae_bots_vehicle_avoid_on() && ae_bots_vehicle_hull_low((float)ae_bots_vehicle_hull(object));
			offer.dud = ae_bots_vehicle_banned(tick->player->team_index, iterator.index, tick->now);
			/* (a tank's trip is the objective's, the goal its driver will drive to (not the walking goal, which can be a place near the
			vehicle: it got in and out four times, goal 95 on foot and 8 in the seat): open ground at that target, far enough) */
			tank_situation = situation;
			if (vehicle_class == AE_BOTS_VEHICLE_SCORPION && offer.seat == AE_BOTS_SEAT_DRIVER)
			{
				struct ae_bots_objective_bot const *objective = &ae_bots_objective_bots[bot_index];
				boolean trip = behaviour != AE_BOTS_FIGHT && objective->target_valid;

				tank_situation.goal_distance = trip ? (float)bots_distance3d(&tick->position, &objective->target) : -1.0f;
				if (trip)
					offer.detour = (float)(bots_distance3d(&tick->position, &entrance) + bots_distance3d(&entrance, &objective->target) -
						bots_distance3d(&tick->position, &objective->target));
				offer.open_route = trip && tank_situation.goal_distance >= AE_BOTS_TANK_DRIVE_GOAL && !situation.roams &&
					!situation.fighting && !situation.carrying;
				/* (a roamer (Slayer, owner 0.7.8): open ground where the tank stands; the driver picks its far place itself) */
				if (situation.roams && !situation.fighting && !situation.carrying)
					offer.open_route = ae_bots_vehicle_open_ground(&object->object.position, TRUE);
				/* (open ground at the target, or open ground within 30 units of it where the vehicle stops, as its driver does) */
				if (offer.open_route && trip)
				{
					real_point3d stop;
					long stop_surface;

					offer.open_route = ae_bots_vehicle_open_ground(&objective->target, TRUE) ||
						ae_bots_vehicle_parking(state, &objective->target, &stop, &stop_surface);
				}
			}
			score = ae_bots_vehicle_seat_score(&tank_situation, &offer);
			if (ae_bots_trace_level() > 0)
			{
				platform_log("bots: trace %ld bot %ld vehicle %lx %s seat %d %s: distance %.1f off its way %.1f detour %.1f speed %.1f "
					"alive %d upright %d driver %d reserved %d left %d goal %.1f fighting %d winning %d carrying %d holds %d: "
					"score %.2f", tick->now, bot_index + 1, iterator.index, ae_bots_vehicle_class_name(vehicle_class),
					(int)seat_index, ae_bots_vehicle_seat_name(offer.seat), offer.distance, offer.off_route, offer.detour, offer.speed,
					offer.alive, offer.upright, offer.driver, offer.reserved, offer.recently_left, situation.goal_distance,
					situation.fighting, situation.winning, situation.carrying, situation.holds_place, score);
			}
			if (ae_bots_events_on() && score > 0.0f && vehicle_class == AE_BOTS_VEHICLE_SCORPION && offer.seat == AE_BOTS_SEAT_DRIVER)
				platform_log("bots: ev=tank_offer bot=%ld t=%ld goal %.1f detour %.1f score %.2f", bot_index + 1, tick->now,
					tank_situation.goal_distance, offer.detour, score);
			if (score > best_score)
			{
				best_score = score;
				best_vehicle = iterator.index;
				best_seat_index = seat_index;
				best_seat = (short)offer.seat;
			}
		}
	}
	/* (the UT spike, Snow Grove CTF 10-26: "still struggling loading up these warthogs at the start": gunners got in
	first and waited 12 s for drivers who went elsewhere: a vehicle with no driver and no bot going for its wheel: the
	wheel first, when it may drive) */
	if (best_vehicle != NONE && best_seat != AE_BOTS_SEAT_DRIVER && situation.may_drive && ae_bots_ut_on() &&
		ae_bots_vehicle_driver(tick->player, tick->unit, best_vehicle) == AE_BOTS_DRIVER_NONE)
	{
		short seat_count = ae_bots_vehicle_seat_count(best_vehicle), seat_index;

		for (seat_index = 0; seat_index < seat_count; seat_index++)
		{
			long occupant = NONE;

			if (ae_bots_vehicle_seat_role(best_vehicle, seat_index) == AE_BOTS_SEAT_DRIVER &&
				!ae_bots_vehicle_reserved(bot_index, best_vehicle, seat_index) &&
				unit_can_enter_seat(tick->player->unit_index, best_vehicle, seat_index, &occupant))
			{
				best_seat_index = seat_index;
				best_seat = AE_BOTS_SEAT_DRIVER;
				break;
			}
		}
	}
	if (best_vehicle != NONE)
	{
		state->target_vehicle_index = best_vehicle;
		state->target_seat_index = best_seat_index;
		state->target_seat = best_seat;
		state->target_tick = tick->now;
		state->near_tick = NONE;
		bot->path.valid = FALSE;
	}
}

static void ae_bots_vehicle_drop_target(struct bots_bot *bot, struct ae_bots_vehicle_bot *state, long now)
{
	if (state->target_vehicle_index == NONE)
		return;
	state->left_vehicle_index = state->target_vehicle_index;
	state->left_until_tick = now + AE_BOTS_VEHICLE_LEFT_TICKS;
	state->target_vehicle_index = NONE;
	if (bot->goal_kind == _bots_goal_roam)
		bot->goal_kind = _bots_goal_none;
}

/* the seat it goes for is still worth going for; its entrance */
static boolean ae_bots_vehicle_target_valid(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct ae_bots_vehicle_bot *state, real_point3d *entrance)
{
	struct object_datum *vehicle = ae_bots_vehicle_get(state->target_vehicle_index);
	real_point3d seat_point;
	long occupant = NONE;

	if (state->target_vehicle_index == ae_bots_marks_vehicle(bot) && (!vehicle || !ae_bots_vehicle_alive(vehicle) ||
		!ae_bots_vehicle_upright(vehicle) || tick->now - state->target_tick > AE_BOTS_VEHICLE_GO_TICKS))
	{
		ae_bots_why(bot_index, !vehicle || !ae_bots_vehicle_alive(vehicle) ? "the vehicle is gone" :
			!ae_bots_vehicle_upright(vehicle) ? "the vehicle is upside down" : "could not reach the vehicle in time");
	}
	if (!vehicle || !ae_bots_vehicle_alive(vehicle) || !ae_bots_vehicle_upright(vehicle) ||
		(ae_bots_vehicle_avoid_on() && state->target_vehicle_index != ae_bots_marks_vehicle(bot) &&
			ae_bots_vehicle_hull_low((float)ae_bots_vehicle_hull(vehicle))) ||
		ae_bots_vehicle_speed(vehicle) > AE_BOTS_VEHICLE_ENTER_SPEED * 2.0f ||
		tick->now - state->target_tick > AE_BOTS_VEHICLE_GO_TICKS ||
		(state->near_tick != NONE && tick->now - state->near_tick > AE_BOTS_VEHICLE_BOARD_TICKS) ||
		ae_bots_vehicle_holds_now(state, ae_bots_vehicle_behaviour(bot, bot_index), tick->now) ||
		(state->target_seat != AE_BOTS_SEAT_PASSENGER && ae_bots_vehicle_carrying(bot, bot_index)) ||
		!unit_can_enter_seat(tick->player->unit_index, state->target_vehicle_index, state->target_seat_index, &occupant) ||
		!unit_get_seat_entrance_point(tick->player->unit_index, state->target_vehicle_index, state->target_seat_index, entrance,
			&seat_point, NULL))
	{
		return FALSE;
	}
	/* (a passenger's ride: only while a teammate drives it) */
	if (state->target_seat == AE_BOTS_SEAT_PASSENGER &&
		ae_bots_vehicle_driver(tick->player, tick->unit, state->target_vehicle_index) != AE_BOTS_DRIVER_TEAMMATE)
	{
		return FALSE;
	}
	return TRUE;
}

/* (the UT spike, Sidewinder 10-25) where a vehicle may drive: a goal out in the open, a point on the way under a roof
only in a through hall (rules below, owner's words from games 3 and 4); HALO_BOTS_UT=0 keeps the old goals */
static boolean ae_bots_vehicle_open_ground(real_point3d const *point, boolean goal)
{
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
	struct collision_result collision;
	real_point3d start = *point;
	real_vector3d vector = { 0.0f, 0.0f, 8.0f };
	unsigned walls = 0, count = 0;
	boolean roof;
	long side;
	char const *ut = getenv("HALO_BOTS_UT");

	if (ut && ut[0] == '0')
		return TRUE;
	/* (a vehicle's own probe: a roof within 8 units, walls within 6 at a hood's height, eight sides) */
	start.z += 0.1f;
	roof = collision_test_vector(flags, &start, &vector, NONE, &collision) && collision.type == _collision_result_structure;
	start.z = point->z + 0.6f;
	for (side = 0; side < 8; side++)
	{
		real angle = (real)side * BOTS_PI * 0.25f;

		vector.i = (real)cos(angle) * 6.0f;
		vector.j = (real)sin(angle) * 6.0f;
		vector.k = 0.0f;
		if (collision_test_vector(flags, &start, &vector, NONE, &collision))
		{
			walls |= 1u << side;
			count++;
		}
	}
	/* (a goal: open sky, at most four walls near (owner, Sidewinder game 3: "straight into the interior instead of
	driving around the big space outside")) */
	if (goal)
		return !roof && count <= 4;
	/* (under a roof only a through hall: no walls near, or one opposite pair, a tunnel's sides (owner, Sidewinder game
	4: a warthog driven into a base's barrier: "only in the one middle hall that can cross the map faster")) */
	if (roof)
		return count == 0 || (count == 2 && ((walls >> 4) & 0x0F) == (walls & 0x0F));
	return count <= 6;
}

/* (the UT spike) a vehicle's stop for an indoor goal: the open ground nearest it within 30 units (cached while the goal
stays put); FALSE when the goal is open ground itself, or none is near */
static boolean ae_bots_vehicle_parking(struct ae_bots_vehicle_bot *state, real_point3d const *goal, real_point3d *stop,
	long *surface_index)
{
	long index, best = NONE;
	real best_distance = 30.0f;

	if (state->parking_valid && bots_distance3d(&state->parking_for, goal) < 3.0f)
	{
		if (state->parking_index == NONE)
			return FALSE;
		*stop = bots_globals.roam_points[state->parking_index];
		*surface_index = bots_globals.roam_surfaces[state->parking_index];
		return TRUE;
	}
	state->parking_valid = TRUE;
	state->parking_for = *goal;
	state->parking_index = NONE;
	{
		char const *ut = getenv("HALO_BOTS_UT");

		if ((ut && ut[0] == '0') || ae_bots_vehicle_open_ground(goal, TRUE))
			return FALSE;
	}
	for (index = 0; index < bots_globals.roam_point_count; index++)
	{
		real distance = bots_distance3d(&bots_globals.roam_points[index], goal);

		if (distance < best_distance && ae_bots_vehicle_open_ground(&bots_globals.roam_points[index], TRUE))
		{
			best_distance = distance;
			best = index;
		}
	}
	state->parking_index = best;
	if (best == NONE)
		return FALSE;
	*stop = bots_globals.roam_points[best];
	*surface_index = bots_globals.roam_surfaces[best];
	return TRUE;
}

boolean ae_bots_vehicle_goal(struct bots_bot *bot, long player_index, real_point3d const *position, boolean fighting)
{
	long bot_index = ae_bots_vehicle_index(bot);
	struct ae_bots_vehicle_bot *state;
	struct object_datum *vehicle;
	real_point3d entrance, ground, seat_point;
	long surface_index;

	(void)player_index;
	(void)position;
	(void)fighting;
	/* (an Infection zombie fights on foot: infection.c's seats refuse it) */
	if (bot_index < 0 || bot_index >= BOTS_BRAINS || !ae_bots_vehicle_setting() || ae_bots_zombie(bot->unit_index))
		return FALSE;
	state = ae_bots_vehicle_state(bot, bot_index);
	/* (NEED A RIDE's driver: to the caller, whatever its mode) */
	if (state->vehicle_index != NONE && state->seat == AE_BOTS_SEAT_DRIVER && bot->unit_index != NONE &&
		object_get(bot->unit_index)->object.parent_object_index == state->vehicle_index && ae_bots_marks_ride_goal(bot, position))
	{
		return TRUE;
	}
	/* (Slayer's driver: a roaming place far off, kept until it is there: a goal that changed each time an enemy was
	seen or a nearer place came up had it turning in circles) */
	if (state->vehicle_index != NONE && state->seat == AE_BOTS_SEAT_DRIVER && bot->unit_index != NONE &&
		object_get(bot->unit_index)->object.parent_object_index == state->vehicle_index &&
		ae_bots_vehicle_behaviour(bot, bot_index) == AE_BOTS_FIGHT)
	{
		long now = game_time_get();

		if (!state->drive_goal_valid || bots_distance3d(&state->drive_goal, position) < 8.0f ||
			now - state->drive_goal_tick > 40 * TICKS_PER_SECOND)
		{
			short tries;

			state->drive_goal_valid = FALSE;
			for (tries = 0; tries < 6; tries++)
			{
				bots_pick_roam_goal(bot, position);
				if (bot->goal_kind == _bots_goal_roam && bots_distance3d(&bot->goal_point, position) >= AE_BOTS_VEHICLE_DRIVE_GOAL &&
					ae_bots_vehicle_open_ground(&bot->goal_point, TRUE))
				{
					break;
				}
			}
			if (bot->goal_kind == _bots_goal_roam && ae_bots_vehicle_open_ground(&bot->goal_point, TRUE))
			{
				state->drive_goal_valid = TRUE;
				state->drive_goal = bot->goal_point;
				state->drive_goal_surface_index = bot->goal_surface_index;
				state->drive_goal_tick = now;
			}
			/* (none of bots.c's picks: any roaming place far enough on open ground, from a random one on, 24 looked at;
			with none the driver parked where it was, a still target (owner 11-01, Blood Gulch's bases)) */
			else if (bots_globals.roam_point_count > 0)
			{
				long first = (long)(bots_random(bot) % (unsigned long)bots_globals.roam_point_count), look;

				for (look = 0; look < 24 && look < bots_globals.roam_point_count; look++)
				{
					long index = (first + look) % bots_globals.roam_point_count;

					if (bots_distance3d(&bots_globals.roam_points[index], position) >= AE_BOTS_VEHICLE_DRIVE_GOAL &&
						ae_bots_vehicle_open_ground(&bots_globals.roam_points[index], TRUE))
					{
						state->drive_goal_valid = TRUE;
						state->drive_goal = bots_globals.roam_points[index];
						state->drive_goal_surface_index = bots_globals.roam_surfaces[index];
						state->drive_goal_tick = now;
						break;
					}
				}
			}
		}
		if (state->drive_goal_valid)
			bots_set_goal(bot, _bots_goal_roam, &state->drive_goal, state->drive_goal_surface_index);
		return state->drive_goal_valid;
	}
	/* (a rider: its objective's goal (the flag, the hill...), where its driver goes or it gets out; never bots.c's
	weapon close by, which made a rider 'there' at once; Slayer's gunner and passenger have none) */
	if (state->vehicle_index != NONE && bot->unit_index != NONE &&
		object_get(bot->unit_index)->object.parent_object_index == state->vehicle_index)
	{
		struct ae_bots_objective_bot const *objective = &ae_bots_objective_bots[bot_index];

		if (ae_bots_vehicle_behaviour(bot, bot_index) != AE_BOTS_FIGHT && objective->target_valid)
		{
			real_point3d ground;
			long surface_index = bots_surface_below(&objective->target, &ground);

			if (surface_index == NONE)
				ground = objective->target;
			/* (the UT spike, Snow Grove CTF 10-26: "still trying to drive in the interior": the flag sits inside a
			base: the vehicle stops at the open ground nearest it (within 30 units) and all get out there) */
			ae_bots_vehicle_parking(state, &ground, &ground, &surface_index);
			bots_set_goal(bot, _bots_goal_roam, &ground, surface_index);
		}
		else if (state->seat != AE_BOTS_SEAT_DRIVER)
			bot->goal_kind = _bots_goal_none;
		else
			return FALSE;
		return TRUE;
	}
	if (state->target_vehicle_index == NONE && state->vehicle_index == NONE && bot->unit_index != NONE &&
		object_get(bot->unit_index)->object.parent_object_index == NONE && ae_bots_ut_flip_goal(bot, position))
	{
		return TRUE;
	}
	if (state->target_vehicle_index == NONE || state->vehicle_index != NONE)
		return FALSE;
	vehicle = ae_bots_vehicle_get(state->target_vehicle_index);
	if (!vehicle || bot->unit_index == NONE || object_get(bot->unit_index)->object.parent_object_index != NONE ||
		!unit_get_seat_entrance_point(bot->unit_index, state->target_vehicle_index, state->target_seat_index, &entrance,
			&seat_point, NULL))
	{
		return FALSE;
	}
	/* (the ground under the entrance, as the walkable surfaces know it; a vehicle's surface beside it) */
	entrance.z += 0.3f;
	surface_index = bots_surface_below(&entrance, &ground);
	if (surface_index == NONE)
		ground = entrance;
	bots_set_goal(bot, _bots_goal_roam, &ground, surface_index);
	return TRUE;
}

/* the last steps to the seat's entrance, and the action button there */
static void ae_bots_vehicle_board(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct ae_bots_vehicle_bot *state)
{
	real_point3d entrance;
	real distance;

	if (!ae_bots_vehicle_target_valid(bot, bot_index, tick, state, &entrance))
	{
		if (ae_bots_events_on())
		{
			struct object_datum *vehicle = ae_bots_vehicle_get(state->target_vehicle_index);
			long occupant = NONE;
			char extra[120];

			snprintf(extra, sizeof(extra), "walked=%.1f near=%.1f speed=%.1f alive=%d up=%d holds=%d carrying=%d free=%d",
				(double)(tick->now - state->order_tick) / TICKS_PER_SECOND,
				state->near_tick != NONE ? (double)(tick->now - state->near_tick) / TICKS_PER_SECOND : -1.0,
				vehicle ? (double)ae_bots_vehicle_speed(vehicle) : -1.0, vehicle ? ae_bots_vehicle_alive(vehicle) != 0 : 0, vehicle ? ae_bots_vehicle_upright(vehicle) != 0 : 0,
				ae_bots_vehicle_holds_now(state, ae_bots_vehicle_behaviour(bot, bot_index), tick->now) != 0, ae_bots_vehicle_carrying(bot, bot_index) != 0,
				vehicle ? unit_can_enter_seat(tick->player->unit_index, state->target_vehicle_index, state->target_seat_index, &occupant) != 0 : 0);
			ae_bots_event_line(bot_index, tick->now, "seat_lost", -1, -1.0f, extra);
		}
		ae_bots_vehicle_drop_target(bot, state, tick->now);
		return;
	}
	distance = bots_distance2d(&entrance, &tick->position);
	if (distance > AE_BOTS_VEHICLE_APPROACH)
	{
		/* (while it fights, it still makes for the seat: losing, a gun's seat may save it) */
		real direction;

		/* (a fight sets no goal: a path for somewhere else is no way to the seat; near, straight at it) */
		if (tick->fighting && distance <= AE_BOTS_VEHICLE_FIGHT_STRAIGHT &&
			(bot->goal_kind != _bots_goal_roam || bots_distance3d(&bot->goal_point, &entrance) > 4.0f))
		{
			tick->move_direction = (real)atan2(entrance.y - tick->position.y, entrance.x - tick->position.x);
			tick->moving = TRUE;
			tick->throttle_scale = 1.0f;
		}
		else if (tick->fighting && bots_follow_path(bot, tick->player->unit_index, &tick->position, &direction))
		{
			tick->move_direction = direction;
			tick->moving = TRUE;
			tick->throttle_scale = 1.0f;
		}
		return;
	}
	if (state->near_tick == NONE)
		state->near_tick = tick->now;
	/* (the game offers the seat it wants: still, the action button, a tick held, a tick let go) */
	if (tick->player->action_result == _player_action_result_enter_vehicle &&
		tick->player->action_object_index == state->target_vehicle_index &&
		tick->player->action_seat_index == state->target_seat_index)
	{
		tick->moving = FALSE;
		if (state->press_tick != tick->now - 1)
		{
			tick->flags |= FLAG(_unit_control_action_bit);
			state->press_tick = tick->now;
		}
		tick->flags &= ~FLAG(_unit_control_swap_weapons_bit);
		return;
	}
	/* (on to the entrance, slower near it) */
	if (distance > AE_BOTS_VEHICLE_AT_ENTRANCE * 0.5f)
	{
		tick->move_direction = (real)atan2(entrance.y - tick->position.y, entrance.x - tick->position.x);
		tick->moving = TRUE;
		tick->throttle_scale = distance < 1.0f ? 0.4f : 0.7f;
	}
	else
		tick->moving = FALSE;
}

/* ---------- in a seat */

/* the gunner's or the passenger's look while it does not fight: about the way the vehicle goes, a sweep to each side */
static void ae_bots_vehicle_look_about(struct bots_bot *bot, struct bots_tick *tick, struct object_datum *vehicle)
{
	real heading = (real)atan2(vehicle->object.forward.j, vehicle->object.forward.i);
	real sweep = (real)sin((real)tick->now * 0.04f + (real)(bot->player_index & 0xFF)) * 1.3f;
	real off = bots_angle_difference(heading + sweep, bot->yaw);
	real turn = 6.0f * BOTS_DEGREES;

	bot->yaw += PIN(off, -turn, turn);
	bot->pitch += PIN(-bot->pitch, -0.05f, 0.05f);
}

/* the driving spike: steering for the route's next point, the throttle from the rules */
/* a Scorpion's driver: the fight's aim says when it is on target; the cannon by presses, the chain gun held */
static void ae_bots_tank_fire(struct bots_tick *tick, struct ae_bots_vehicle_bot *state)
{
	boolean on_target = tick->fighting && TEST_FLAG(tick->flags, _unit_control_weapon_primary_trigger_bit);
	int cannon = 0, chain_gun = 0;

	tick->flags &= ~(FLAG(_unit_control_weapon_primary_trigger_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit));
	if (!on_target)
		return;
	ae_bots_tank_guns((float)tick->target_distance, &cannon, &chain_gun);
	if (cannon && tick->now >= state->tank_press_tick)
	{
		tick->flags |= FLAG(_unit_control_weapon_primary_trigger_bit);
		state->tank_press_tick = tick->now + AE_BOTS_TANK_SHELL_PRESS_TICKS;
	}
	if (chain_gun)
		tick->flags |= FLAG(_unit_control_weapon_secondary_trigger_bit);
}

/* the look-ahead and the riders' hop-off are on unless HALO_BOTS_AVOID=0 (the A/B) */
static boolean ae_bots_vehicle_avoid_on(void)
{
	static int on = -1;

	if (on < 0)
	{
		char const *value = getenv("HALO_BOTS_AVOID");

		on = value && value[0] == '0' ? 0 : 1;
	}
	return on > 0;
}

/* LOOK-AHEAD: how far clear the way is straight ahead (two rays a hood's width apart and the middle), and 35 degrees to
each side, out to a reach that grows with the speed; rocks, scenery, machines and the map's walls count. Every other tick. */
#define AE_BOTS_DRIVE_PROBE_SIDE 1.1f
/* (SPEED-AWARE DRIVING) the vehicle tag's own top speed (the AE ghost's, after the tune) against the stock one */
real *ae_vehicle_definition_speeds(long definition_index);
static real ae_bots_vehicle_scale_of(struct ae_bots_vehicle_bot const *state, struct object_datum const *vehicle)
{
	real *speeds;

	if (state->vehicle_class != AE_BOTS_VEHICLE_GHOST || vehicle->definition_index == NONE)
		return 1.0f;
	speeds = ae_vehicle_definition_speeds(vehicle->definition_index);
	return speeds ? (real)ae_bots_vehicle_speed_scale(state->vehicle_class, (float)speeds[0]) : 1.0f;
}

/* the vehicle's own top speed (units a second, its tag's maximum forward speed, after any AE tune); 0 when unknown */
static real ae_bots_vehicle_top_speed(struct object_datum const *vehicle)
{
	real *speeds;

	if (vehicle->definition_index == NONE)
		return 0.0f;
	speeds = ae_vehicle_definition_speeds(vehicle->definition_index);
	return speeds && speeds[0] > 0.0f ? speeds[0] * TICKS_PER_SECOND : 0.0f;
}

static boolean ae_bots_drive_obstacles(void);

static void ae_bots_vehicle_probe(struct ae_bots_vehicle_bot *state, struct object_datum *vehicle, long vehicle_index,
	real heading, real forward_speed, long now, real *reach_out)
{
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
	/* (the low set: objects only, so rising ground and lips under it are not taken for rocks) */
	unsigned long low_flags = FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
	real scale = ae_bots_vehicle_scale_of(state, vehicle);
	real reach = 6.0f + (forward_speed > 0.0f ? forward_speed * 0.9f * scale : 0.0f);
	real forward_x = (real)cos(heading), forward_y = (real)sin(heading);
	real across[3] = { 0.0f, AE_BOTS_DRIVE_PROBE_SIDE, -AE_BOTS_DRIVE_PROBE_SIDE };
	real angles[2] = { 35.0f * BOTS_DEGREES, -35.0f * BOTS_DEGREES };
	struct collision_result collision;
	long index;

	if (reach > 24.0f * scale)
		reach = 24.0f * scale;
	*reach_out = reach;
	if (now - state->probe_tick < 2 && now >= state->probe_tick)
		return;
	state->probe_tick = now;
	state->probe_ahead = reach;
	state->probe_left = state->probe_right = 8.0f;
	/* (the rays leave at 0.6 above the origin, and pass over a low rock; with bots.drive_obstacles a second set leaves
	at 0.25, objects only: the same three ahead and the two at 35 degrees) */
	for (index = 0; index < 6; index++)
	{
		real_point3d start = vehicle->object.position;
		real_vector3d vector;

		if (index >= 3 && !ae_bots_drive_obstacles())
			break;
		start.z += index >= 3 ? AE_BOTS_OBSTACLE_LOW_RAY : 0.6f;
		start.x += -forward_y * across[index % 3];
		start.y += forward_x * across[index % 3];
		vector.i = forward_x * reach;
		vector.j = forward_y * reach;
		vector.k = 0.0f;
		if (collision_test_vector(index >= 3 ? low_flags : flags, &start, &vector, vehicle_index, &collision) &&
			collision.t * reach < state->probe_ahead)
			state->probe_ahead = collision.t * reach;
	}
	for (index = 0; index < 4; index++)
	{
		real_point3d start = vehicle->object.position;
		real_vector3d vector;
		real *clear = index % 2 == 0 ? &state->probe_left : &state->probe_right;

		if (index >= 2 && !ae_bots_drive_obstacles())
			break;
		start.z += index >= 2 ? AE_BOTS_OBSTACLE_LOW_RAY : 0.6f;
		vector.i = (real)cos(heading + angles[index % 2]) * 8.0f;
		vector.j = (real)sin(heading + angles[index % 2]) * 8.0f;
		vector.k = 0.0f;
		if (collision_test_vector(index >= 2 ? low_flags : flags, &start, &vector, vehicle_index, &collision) &&
			collision.t * 8.0f < *clear)
			*clear = collision.t * 8.0f;
	}
}

/* PLANNED DRIVING (ae_bots_vehicle_rules.h): on unless debug.bots_drive_classic, read each tick, so the dev console's
"config debug.bots_drive_classic on|off" switches it mid-game for an A/B */
unsigned long config_changes(void); /* port/linux/src/port_config.c, as ae_bots_travel.c declares it */

static boolean ae_bots_drive_planned(void)
{
	/* (read again only when a setting changed: asked several times a driver a tick, and config_boolean searches every setting) */
	static unsigned long changes = 0xFFFFFFFFUL;
	static boolean planned = TRUE;

	if (config_changes() != changes)
	{
		changes = config_changes();
		planned = (boolean)!config_boolean("debug.bots_drive_classic");
	}
	return planned;
}

/* the dodge's per-bot state (ae_bots_vehicle_dodge; each game starts over, ae_bots_vehicle_reset) */
static long ae_bots_dodge_tick[BOTS_BRAINS];
/* (the side a driver passes on is held a second, so two close obstacles on either side of its line cannot flip it each tick) */
static long ae_bots_dodge_hold_until[BOTS_BRAINS];
static int ae_bots_dodge_hold_side[BOTS_BRAINS];

/* SCENERY OBSTACLES (ae_bots_vehicle_rules.h): on unless bots.drive_obstacles is off, read when a setting changed as the
planned driving is; the dev console's "config bots.drive_obstacles on|off" switches it mid-game for an A/B */
static boolean ae_bots_drive_obstacles(void)
{
	static unsigned long changes = 0xFFFFFFFFUL;
	static boolean on = TRUE;

	if (config_changes() != changes)
	{
		changes = config_changes();
		on = (boolean)config_boolean("bots.drive_obstacles");
	}
	return on;
}

/* SCENERY FOOTPRINTS (ae_bots_vehicle_rules.h): an object's circle where a vehicle meets it, measured once at the map's load:
the ground under its bounding sphere's centre, then rays at the footprint heights over that ground from all round it towards
the centre, objects only; the points of this object they hit make the circle (ae_bots_footprint_fit), spanning the heights
they hit at. FALSE when no ray meets it (it is above the vehicles). */
static boolean ae_bots_obstacle_measure(long object_index, struct object_datum *object, float *centre_x, float *centre_y,
	float *zlo, float *zhi, float *radius)
{
	static real const heights[AE_BOTS_FOOTPRINT_HEIGHT_COUNT] = AE_BOTS_FOOTPRINT_HEIGHTS;
	unsigned long object_flags = FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit) | FLAG(_collision_test_front_facing_surfaces_bit);
	unsigned long ground_flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit);
	real_point3d centre = object->object.bounding_sphere_center;
	real bounding = object->object.bounding_sphere_radius > 0.1f ? object->object.bounding_sphere_radius : 0.1f;
	real reach = bounding + 0.5f, ground = centre.z - bounding;
	float hit_x[AE_BOTS_FOOTPRINT_RAYS * AE_BOTS_FOOTPRINT_HEIGHT_COUNT], hit_y[AE_BOTS_FOOTPRINT_RAYS * AE_BOTS_FOOTPRINT_HEIGHT_COUNT];
	float lowest = 1e30f, highest = -1e30f;
	struct collision_result collision;
	int hits = 0, height, ray;

	/* (the ground under it: the level's first surface down from its centre) */
	{
		real_point3d start = centre;
		real_vector3d down = { 0.0f, 0.0f, -(2.0f * bounding + 6.0f) };

		start.z += 0.1f;
		if (collision_test_vector(ground_flags, &start, &down, NONE, &collision))
			ground = collision.point.z;
	}
	for (height = 0; height < AE_BOTS_FOOTPRINT_HEIGHT_COUNT; height++)
	{
		for (ray = 0; ray < AE_BOTS_FOOTPRINT_RAYS; ray++)
		{
			real angle = (real)ray * (real)(2.0 * 3.14159265358979 / AE_BOTS_FOOTPRINT_RAYS);
			real_point3d start;
			real_vector3d vector;

			start.x = centre.x + reach * (real)cos(angle);
			start.y = centre.y + reach * (real)sin(angle);
			start.z = ground + heights[height];
			vector.i = -2.0f * reach * (real)cos(angle);
			vector.j = -2.0f * reach * (real)sin(angle);
			vector.k = 0.0f;
			/* (another object in front of this one: that ray tells nothing of this one) */
			if (!collision_test_vector(object_flags, &start, &vector, NONE, &collision) ||
				collision.type != _collision_result_object || collision.object_index != object_index)
			{
				continue;
			}
			hit_x[hits] = (float)collision.point.x;
			hit_y[hits] = (float)collision.point.y;
			hits++;
			if (heights[height] < lowest)
				lowest = (float)heights[height];
			if (heights[height] > highest)
				highest = (float)heights[height];
		}
	}
	if (!ae_bots_footprint_fit(hit_x, hit_y, hits, centre_x, centre_y, radius))
		return FALSE;
	*zlo = (float)ground + lowest - 0.4f;
	*zhi = (float)ground + highest + 0.4f;
	return TRUE;
}

/* (bots.c's hook as the map gets ready) the placed scenery objects a vehicle can hit: each with a collision model, whatever its
size (owner 2026-11-14: bushes have collision for vehicles); a model-less object is skipped, and so are machines and anything named
a door or a gate (they open or are driven through: never dodged). Its circle is its measured footprint (above); one no ray meets
is above the vehicles and is skipped. The first AE_BOTS_OBSTACLE_MAXIMUM are kept, in the order the objects are placed; the log
line counts what was dropped. */
static void ae_bots_obstacles_collect(void)
{
	struct object_iterator iterator;
	long skipped = 0, passable = 0, dropped = 0, above = 0, measured = 0, keepouts, learnt;

	ae_path_cost_obstacles_clear();
	object_iterator_new(&iterator, _object_mask_scenery, 0);
	while (object_iterator_next(&iterator))
	{
		struct object_datum *object = object_get(iterator.index);
		struct object_definition *definition = object_definition_get(object->definition_index);
		float x, y, zlo, zhi, radius;

		if (!definition || !ae_bots_obstacle_keep(definition->object.collision_model.index != NONE))
		{
			skipped++;
			continue;
		}
		if (ae_bots_obstacle_name_is_passable(tag_get_name(object->definition_index)))
		{
			passable++;
			continue;
		}
		if (ae_path_cost_obstacle_count() >= AE_BOTS_OBSTACLE_MAXIMUM)
		{
			dropped++;
			continue;
		}
		if (!ae_bots_obstacle_measure(iterator.index, object, &x, &y, &zlo, &zhi, &radius))
		{
			above++;
			continue;
		}
		measured++;
		ae_path_cost_obstacle_add_span(x, y, zlo, zhi, radius, iterator.index);
	}
	/* (BOT NAV, ae_bot_nav.h: the map file's keepouts, rocks and trees the scenery misses, obstacles as the scenery's are) */
	keepouts = ae_bot_nav_add_keepouts();
	/* (the circles drivers hit in earlier games, wider, ae_bots_learnt.h) */
	learnt = ae_bots_learnt_apply_obstacles();
	if (ae_bots_events_on())
		platform_log("bots: ev=drive_obstacles count=%d measured=%ld above_vehicles=%ld skipped_no_collision=%ld "
			"skipped_door_or_gate=%ld dropped=%ld keepouts=%ld learnt=%ld", ae_path_cost_obstacle_count(), measured, above,
			skipped, passable, dropped, keepouts, learnt);
}

/* DRIVE SPOTS (ae_bots_vehicle_rules.h): this game's troubles by place, and the ev=drive_spots line naming the worst */
static struct
{
	int count;
	struct ae_bots_drive_spot spot[AE_BOTS_DRIVE_SPOTS];
} ae_bots_drive_spots;

int ae_bots_drive_spot_count(void)
{
	return ae_bots_drive_spots.count;
}

struct ae_bots_drive_spot const *ae_bots_drive_spot_get(int index)
{
	return index >= 0 && index < ae_bots_drive_spots.count ? &ae_bots_drive_spots.spot[index] : NULL;
}

static void ae_bots_drive_spots_report(char const *map)
{
	int order[5], count = ae_bots_drive_spots_worst(ae_bots_drive_spots.spot, ae_bots_drive_spots.count, order, 5), index;
	char text[900];
	int used;

	if (count <= 0)
		return;
	used = snprintf(text, sizeof text, "bots: ev=drive_spots map=%s spots=%d worst:", map ? map : "?",
		ae_bots_drive_spots.count);
	for (index = 0; index < count && used > 0 && used < (int)sizeof text; index++)
	{
		struct ae_bots_drive_spot const *spot = &ae_bots_drive_spots.spot[order[index]];

		used += snprintf(text + used, sizeof text - (size_t)used, " (%.1f %.1f %.1f) crash %d wedge %d stuck %d hit %s;",
			(double)spot->x, (double)spot->y, (double)spot->z, spot->crashes, spot->wedges, spot->stucks,
			spot->hit[0] ? spot->hit : "none");
	}
	platform_log("%s", text);
}

/* the drive counters of each mode (classic, planned), for debug.bot_events' "bots: ev=drive_stats" line once a minute: drive
time, distance, bumps, backing-offs, wedges, time stuck (ae_bots_vehicle_rules.h), and the bots that got in a vehicle (over
AE_BOTS_DRIVE_BOARD_MOVING units a second: on the move) */
#define AE_BOTS_DRIVE_BOARD_MOVING 1.0f
static struct
{
	long map_tick;
	long report_tick;
	struct
	{
		double ticks, distance;
		long bumps, reverses, wedges, stuck_ticks;
		/* (bots getting in, and those getting in a vehicle on the move: over BOARD_MOVING) */
		long boards, boards_moving;
	} mode[2];
	long last_tick[BOTS_BRAINS];
	real_point3d last_position[BOTS_BRAINS];
	real last_speed[BOTS_BRAINS];
	boolean was_reversing[BOTS_BRAINS];
	long last_wedges[BOTS_BRAINS];
} ae_bots_drive_stats;

/* (bots.c's hook, each map or game as it gets ready) the drive counters and the learnt wedges start over: a game's surface
indices are its own map's, and a replay of the map starts from no wedges as the first game did */
static void ae_bots_vehicle_reset(void)
{
	csmemset(&ae_bots_drive_stats, 0, sizeof(ae_bots_drive_stats));
	ae_bots_drive_spots.count = 0;
	ae_path_cost_wedges_clear();
	/* (0.9.3: the wedges of earlier games on this map, ae_bots_learnt.h) */
	ae_bots_learnt_apply_wedges();
	ae_path_cost_obstacles_on(ae_bots_drive_obstacles());
	csmemset(ae_bots_vehicle_duds, 0, sizeof(ae_bots_vehicle_duds));
	csmemset(ae_bots_dodge_tick, 0, sizeof(ae_bots_dodge_tick));
	csmemset(ae_bots_dodge_hold_until, 0, sizeof(ae_bots_dodge_hold_until));
	csmemset(ae_bots_dodge_hold_side, 0, sizeof(ae_bots_dodge_hold_side));
	ae_bots_obstacles_collect();
}

static void ae_bots_drive_stats_report(long now)
{
	int mode;
	char const *map = main_get_multiplayer_map_name() && main_get_multiplayer_map_name()[0] ? main_get_multiplayer_map_name() :
		main_get_map_name();

	ae_bots_drive_stats.report_tick = now;
	if (!ae_bots_events_on())
		return;
	for (mode = 0; mode < 2; mode++)
	{
		if (ae_bots_drive_stats.mode[mode].ticks <= 0.0)
			continue;
		platform_log("bots: ev=drive_stats mode=%s map=%s drive_s=%.0f dist=%.0f bumps=%ld reverses=%ld wedges=%ld stuck_s=%.1f "
			"boards=%ld boards_moving=%ld (minute)",
			mode ? "planned" : "classic", map, ae_bots_drive_stats.mode[mode].ticks / TICKS_PER_SECOND,
			ae_bots_drive_stats.mode[mode].distance, ae_bots_drive_stats.mode[mode].bumps, ae_bots_drive_stats.mode[mode].reverses,
			ae_bots_drive_stats.mode[mode].wedges, (double)ae_bots_drive_stats.mode[mode].stuck_ticks / TICKS_PER_SECOND,
			ae_bots_drive_stats.mode[mode].boards, ae_bots_drive_stats.mode[mode].boards_moving);
	}
	ae_bots_drive_spots_report(map);
}

/* a driving tick's counters: totals of the game, a minute line while bots drive */
static void ae_bots_drive_stats_count(long bot_index, long now, real_point3d const *position, real forward_speed, real throttle,
	boolean reversing, long wedges)
{
	int mode = ae_bots_drive_planned() ? 1 : 0;

	if (bot_index < 0 || bot_index >= BOTS_BRAINS)
		return;
	/* (the game's first driving tick: its minute lines count from here; ae_bots_vehicle_reset starts each game over) */
	if (ae_bots_drive_stats.map_tick == 0)
	{
		ae_bots_drive_stats.map_tick = now > 0 ? now : 1;
		ae_bots_drive_stats.report_tick = now;
	}
	if (now - ae_bots_drive_stats.last_tick[bot_index] <= 2 && now > ae_bots_drive_stats.last_tick[bot_index])
	{
		ae_bots_drive_stats.mode[mode].ticks += 1.0;
		ae_bots_drive_stats.mode[mode].distance += bots_distance3d(position, &ae_bots_drive_stats.last_position[bot_index]);
		if (ae_bots_drive_bump((float)ae_bots_drive_stats.last_speed[bot_index], (float)forward_speed, (float)throttle))
			ae_bots_drive_stats.mode[mode].bumps++;
		if (ae_bots_drive_stuck((float)forward_speed, (float)throttle))
			ae_bots_drive_stats.mode[mode].stuck_ticks++;
		if (reversing && !ae_bots_drive_stats.was_reversing[bot_index])
			ae_bots_drive_stats.mode[mode].reverses++;
		if (wedges > ae_bots_drive_stats.last_wedges[bot_index])
			ae_bots_drive_stats.mode[mode].wedges += wedges - ae_bots_drive_stats.last_wedges[bot_index];
	}
	ae_bots_drive_stats.last_tick[bot_index] = now;
	ae_bots_drive_stats.last_position[bot_index] = *position;
	ae_bots_drive_stats.last_speed[bot_index] = forward_speed;
	ae_bots_drive_stats.was_reversing[bot_index] = reversing;
	ae_bots_drive_stats.last_wedges[bot_index] = wedges;
	if (now - ae_bots_drive_stats.report_tick >= 60 * TICKS_PER_SECOND)
		ae_bots_drive_stats_report(now);
}

/* THE RECORDER: what a driver ran into, for its crash, wedge and stuck lines (ev=drive_crash, ev=drive_wedge,
ev=drive_stuck): the nearest of the look-ahead's rays straight ahead (the level and objects at 0.6 over the vehicle's
origin, objects only at 0.25; the middle and both sides) out to AE_BOTS_DRIVE_HIT_REACH, the vehicle itself left out */
#define AE_BOTS_DRIVE_HIT_REACH 5.0f
#define AE_BOTS_DRIVE_STUCK_LINE_TICKS (3 * TICKS_PER_SECOND / 2)
struct ae_bots_drive_hit
{
	short type; /* _collision_result_*, NONE: nothing */
	long object_index;
	long surface_index;
	real_point3d point;
};

static void ae_bots_vehicle_hit_ahead(long vehicle_index, struct object_datum *vehicle, real heading,
	struct ae_bots_drive_hit *hit)
{
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit) | FLAG(_collision_test_objects_vehicles_bit);
	unsigned long low_flags = FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit) | FLAG(_collision_test_objects_vehicles_bit);
	real across[3] = { 0.0f, AE_BOTS_DRIVE_PROBE_SIDE, -AE_BOTS_DRIVE_PROBE_SIDE };
	real forward_x = (real)cos(heading), forward_y = (real)sin(heading), nearest = 2.0f;
	struct collision_result collision;
	long index;

	hit->type = NONE;
	hit->object_index = NONE;
	hit->surface_index = NONE;
	hit->point = vehicle->object.position;
	for (index = 0; index < 6; index++)
	{
		real_point3d start = vehicle->object.position;
		real_vector3d vector;

		start.z += index >= 3 ? AE_BOTS_OBSTACLE_LOW_RAY : 0.6f;
		start.x += -forward_y * across[index % 3];
		start.y += forward_x * across[index % 3];
		vector.i = forward_x * AE_BOTS_DRIVE_HIT_REACH;
		vector.j = forward_y * AE_BOTS_DRIVE_HIT_REACH;
		vector.k = 0.0f;
		if (collision_test_vector(index >= 3 ? low_flags : flags, &start, &vector, vehicle_index, &collision) &&
			collision.t < nearest)
		{
			nearest = collision.t;
			hit->type = collision.type;
			hit->object_index = collision.type == _collision_result_object ? collision.object_index : NONE;
			hit->surface_index = collision.type == _collision_result_structure ? collision.surface_index : NONE;
			hit->point = collision.point;
		}
	}
}

/* a tag's last path part (scenery\rocks\boulder_granite_large\boulder_granite_large: boulder_granite_large) */
static char const *ae_bots_drive_tag_leaf(long definition_index)
{
	char const *name = tag_get_name(definition_index), *leaf;

	if (!name)
		return "?";
	for (leaf = name; *name; name++)
	{
		if (*name == '\\' || *name == '/')
			leaf = name + 1;
	}
	return leaf;
}

/* the hit in words: scenery:<tag>, vehicle:<tag>, machine:<tag>, object:<tag>, bsp:<surface>, or none */
static void ae_bots_drive_hit_name(struct ae_bots_drive_hit const *hit, char *text, int size)
{
	struct object_datum *object = hit->object_index != NONE ? object_try_and_get(hit->object_index) : NULL;

	if (hit->type == _collision_result_object && object)
		snprintf(text, (size_t)size, "%s:%s", object->object.type == _object_type_scenery ? "scenery" :
			object->object.type == _object_type_vehicle ? "vehicle" : object->object.type == _object_type_machine ? "machine" :
			"object", ae_bots_drive_tag_leaf(object->definition_index));
	else if (hit->type == _collision_result_structure)
		snprintf(text, (size_t)size, "bsp:%ld", hit->surface_index);
	else
		snprintf(text, (size_t)size, "none");
}

/* the words every recorder line ends with: the map, the vehicle's tag, the route and its next point (route=none off the
routes), the speed, what it hit and where */
static void ae_bots_drive_context(long bot_index, long now, struct object_datum *vehicle, real forward_speed,
	struct ae_bots_drive_hit const *hit, char *text, int size)
{
	char const *map = main_get_multiplayer_map_name() && main_get_multiplayer_map_name()[0] ? main_get_multiplayer_map_name() :
		main_get_map_name();
	char const *route = NULL;
	char hit_name[96];
	int point = -1;

	ae_bots_drive_hit_name(hit, hit_name, (int)sizeof hit_name);
	if (!ae_bot_nav_driver_place(bot_index, now, &route, &point, NULL))
		route = NULL;
	snprintf(text, (size_t)size, "map=%s vehicle=%s route=%s:%d speed=%.1f hit=%s hit_at=(%.1f %.1f %.1f)",
		map ? map : "?", ae_bots_drive_tag_leaf(vehicle->definition_index), route ? route : "none", route ? point : -1,
		(double)forward_speed, hit_name, hit->point.x, hit->point.y, hit->point.z);
}

/* a crash or wedge learnt: into a scenery object, its circle is learnt (wider from now on, and in the learnt file for the
next games; one the rays never measured gets a circle at the hit); into the level or nothing named, the walkable piece
under the vehicle is, at its place (LEARNT WEDGES) */
static void ae_bots_drive_learn(long bot_index, long now, struct object_datum *vehicle, long vehicle_index,
	struct ae_bots_drive_hit const *hit, char const *from)
{
	struct object_datum *object = hit->object_index != NONE ? object_try_and_get(hit->object_index) : NULL;

	if (hit->type == _collision_result_object && object && object->object.type == _object_type_scenery)
	{
		int index, best = -1;
		float best_distance = 1e30f;

		for (index = 0; index < ae_path_cost_obstacle_count(); index++)
		{
			float x, y, radius, zlo, zhi, dx, dy;
			long object_index;

			if (!ae_path_cost_obstacle_get(index, &x, &y, &radius) ||
				!ae_path_cost_obstacle_span(index, &zlo, &zhi, &object_index) || object_index != hit->object_index)
				continue;
			dx = x - (float)hit->point.x;
			dy = y - (float)hit->point.y;
			if (dx * dx + dy * dy < best_distance)
			{
				best_distance = dx * dx + dy * dy;
				best = index;
			}
		}
		if (best >= 0)
		{
			float x, y, radius, zlo, zhi;
			long object_index;

			ae_path_cost_obstacle_get(best, &x, &y, &radius);
			ae_path_cost_obstacle_span(best, &zlo, &zhi, &object_index);
			ae_bots_learnt_obstacle_hit(x, y, zlo + AE_BOTS_OBSTACLE_BODY_BELOW, radius);
			/* (this game too: a step wider a hit, as the learnt file gives the next) */
			ae_path_cost_obstacle_set_radius(best, radius + AE_LEARNT_OBSTACLE_GROW);
			if (ae_bots_events_on())
				platform_log("bots: ev=drive_obstacle_learnt bot=%ld t=%ld obstacle=%d %s at (%.1f %.1f) radius %.2f from=%s",
					bot_index + 1, now, best, ae_bots_drive_tag_leaf(object->definition_index), (double)x, (double)y,
					(double)(radius + AE_LEARNT_OBSTACLE_GROW), from);
		}
		else if (!ae_bots_obstacle_name_is_passable(tag_get_name(object->definition_index)))
		{
			real ground = vehicle->object.position.z;

			ae_bots_learnt_obstacle_hit(hit->point.x, hit->point.y, ground, 0.5f);
			ae_path_cost_obstacle_add_span((float)hit->point.x, (float)hit->point.y,
				(float)ground - AE_BOTS_OBSTACLE_BODY_BELOW, (float)ground + AE_BOTS_OBSTACLE_BODY_ABOVE, 0.5f, hit->object_index);
			if (ae_bots_events_on())
				platform_log("bots: ev=drive_obstacle_learnt bot=%ld t=%ld obstacle=new %s at (%.1f %.1f) radius 0.50 from=%s",
					bot_index + 1, now, ae_bots_drive_tag_leaf(object->definition_index), hit->point.x, hit->point.y, from);
		}
		return;
	}
	{
		real_point3d below;
		long surface = bots_unit_surface(vehicle_index, &below);

		ae_path_cost_wedge(surface);
		ae_bots_learnt_wedge_at(surface, vehicle->object.position.x, vehicle->object.position.y, vehicle->object.position.z);
		if (ae_bots_events_on() && ae_path_cost_wedges(surface) == AE_PATH_WEDGES_TO_AVOID)
			platform_log("bots: ev=drive_wedge_learnt bot=%ld t=%ld surface=%ld at (%.1f %.1f %.1f) from=%s", bot_index + 1, now,
				surface, vehicle->object.position.x, vehicle->object.position.y, vehicle->object.position.z, from);
	}
}

/* SCENERY OBSTACLES, the steering: the line from the vehicle to its next steering point passing within radius + half-width +
margin of an obstacle ahead moves the aim to the side clear of it (away from its centre: the side with more room), the nearest
such obstacle first, so the driver steers round early; the look-ahead stays as the last resort. ev=drive_dodge, at most one a
second a bot. Only obstacles within AE_BOTS_OBSTACLE_DODGE_REACH (stock-vehicle terms, scaled by the vehicle's speed class) of
the vehicle count: a far point's line is still the route's to change. TRUE when the aim moved (desired is its heading). */

static boolean ae_bots_vehicle_dodge(long bot_index, long now, real_point3d const *position, real_point3d const *waypoint,
	real half_width, real speed_scale, real *desired)
{
	real best_along = 1e30f, aim_x = 0.0f, aim_y = 0.0f, reach = AE_BOTS_OBSTACLE_DODGE_REACH * speed_scale;
	int index, best = -1, best_side = 0, side, hold = 0;

	if (!ae_bots_drive_obstacles())
		return FALSE;
	if (bot_index >= 0 && bot_index < BOTS_BRAINS && now < ae_bots_dodge_hold_until[bot_index])
		hold = ae_bots_dodge_hold_side[bot_index];
	for (index = 0; index < ae_path_cost_obstacle_count(); index++)
	{
		float x, y, radius, along, ax, ay, zlo, zhi;
		long object_index;
		real_point3d centre;

		ae_path_cost_obstacle_get(index, &x, &y, &radius);
		centre.x = x;
		centre.y = y;
		centre.z = position->z;
		along = (float)bots_distance2d(position, &centre);
		if (along > reach + radius)
			continue;
		/* (a rock up on a ledge, or a floor below: not at this vehicle's height) */
		if (ae_path_cost_obstacle_span(index, &zlo, &zhi, &object_index) &&
			!ae_bots_obstacle_height_counts((float)position->z, zlo, zhi))
			continue;
		if (ae_bots_obstacle_aim_shift(position->x, position->y, waypoint->x, waypoint->y, x, y, radius + half_width,
			radius + half_width + AE_BOTS_OBSTACLE_MARGIN, hold, &ax, &ay, &side) && along < best_along)
		{
			best_along = along;
			best = index;
			best_side = side;
			aim_x = ax;
			aim_y = ay;
		}
	}
	if (best < 0)
		return FALSE;
	*desired = (real)atan2(aim_y - position->y, aim_x - position->x);
	if (!hold && bot_index >= 0 && bot_index < BOTS_BRAINS)
	{
		ae_bots_dodge_hold_side[bot_index] = best_side;
		ae_bots_dodge_hold_until[bot_index] = now + TICKS_PER_SECOND;
	}
	if (bot_index >= 0 && bot_index < BOTS_BRAINS && now - ae_bots_dodge_tick[bot_index] >= TICKS_PER_SECOND)
	{
		ae_bots_dodge_tick[bot_index] = now;
		if (ae_bots_events_on())
			platform_log("bots: ev=drive_dodge bot=%ld t=%ld obstacle=%d side=%s at (%.1f %.1f)", bot_index + 1, now, best,
				best_side > 0 ? "left" : "right", position->x, position->y);
	}
	return TRUE;
}

static void ae_bots_vehicle_drive_tick(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct ae_bots_vehicle_bot *state, struct object_datum *vehicle)
{
	struct ae_bots_drive_input input;
	struct ae_bots_drive_output output;
	real heading = (real)atan2(vehicle->object.forward.j, vehicle->object.forward.i);
	real speed = ae_bots_vehicle_speed(vehicle);
	real forward_speed = (vehicle->object.translational_velocity.i * vehicle->object.forward.i +
		vehicle->object.translational_velocity.j * vehicle->object.forward.j) * TICKS_PER_SECOND;
	real_point3d const *position = &vehicle->object.position;
	real_point3d waypoint = bot->goal_point, after = bot->goal_point;
	real fight_yaw = bot->yaw, desired;
	boolean have_after = FALSE, spare, at_target = FALSE, avoiding = FALSE;
	real avoid_ahead = 0.0f;
	boolean early_reverse = FALSE, blocked = FALSE, new_goal = FALSE;
	real speed_scale = ae_bots_vehicle_scale_of(state, vehicle);
	/* (BOT NAV, ae_bot_nav.h: on the map's hand-placed routes, and the share of top speed they allow) */
	boolean on_route = FALSE;
	real route_speed = 1.0f;

	csmemset(&input, 0, sizeof(input));
	ae_bots_learnt_drove();
	/* (LEARNT WEDGES, ae_path_cost.h: each game starts with the earlier games' (ae_bots_vehicle_reset, ae_bots_learnt.h);
	the classic driving routes as before) */
	ae_path_cost_wedges_on(ae_bots_drive_planned());
	ae_path_cost_obstacles_on(ae_bots_drive_obstacles());
	if (bot->goal_kind == _bots_goal_none)
	{
		/* (a fight sets no goal: the driver makes for its target, which the laps and charges below turn into a way
		round or through it; it used to stop, a still target in the fight (owner 11-01: "drivers are taking it and
		sitting there")) */
		struct player_datum *target = tick->fighting && bot->target_player_index != NONE ?
			bots_target_player(bot) : NULL;

		if (!target || target->unit_index == NONE)
		{
			tick->moving = FALSE;
			return;
		}
		waypoint = object_get(target->unit_index)->object.position;
		ae_bots_vehicle_world_point(target->unit_index, &waypoint);
		after = waypoint;
		at_target = TRUE;
	}
	/* (the UT spike: a teammate on foot coming to a seat, or a teammate bot on its way to the gunner seat: stopped for it;
	CREW WAIT, ae_bots_vehicle_rules.h: the two are one stop, at most 5 s in all; a teammate's hail is its own) */
	/* (A DRIVER FETCHES A GUNNER, ae_bots_vehicle_rules.h: alone at the wheel, the gun seat empty, a teammate on foot near: it stops
	and honks a few seconds for the gun, then goes) */
	if (state->seat == AE_BOTS_SEAT_DRIVER && state->vehicle_class != AE_BOTS_VEHICLE_SCORPION)
	{
		long held = state->fetch_since_tick != 0 ? tick->now - state->fetch_since_tick : 0;

		if (state->fetch_rest_tick - tick->now > 60 * TICKS_PER_SECOND)
			state->fetch_rest_tick = 0;
		boolean open = ae_bots_vehicle_gunner_seat_open(state->vehicle_index);
		float mate = open && ae_bots_vehicle_riders_aboard(state->vehicle_index) == 1 ?
			ae_bots_vehicle_gunner_mate(bot, bot_index, tick, vehicle) : -1.0f;

		if (ae_bots_vehicle_gunner_fetch(TRUE, open, tick->fighting, ae_bots_vehicle_carrying(bot, bot_index) ||
			ae_bots_vehicle_drives_carrier(bot, bot_index), mate, held, state->fetch_rest_tick - tick->now))
		{
			if (state->fetch_since_tick == 0)
			{
				state->fetch_since_tick = tick->now;
				ae_horn_honk(state->vehicle_index);
				if (ae_bots_events_on())
					platform_log("bots: ev=drive_wait bot=%ld t=%ld reason=fetch_gunner d=%.1f", bot_index + 1, tick->now,
						(double)mate);
			}
			tick->moving = FALSE;
			return;
		}
		if (held >= AE_BOTS_GUNNER_FETCH_TICKS)
			state->fetch_rest_tick = tick->now + AE_BOTS_GUNNER_FETCH_REST_TICKS;
		state->fetch_since_tick = 0;
	}
	{
		boolean riders = ae_bots_ut_wait_riders(bot, tick, state, vehicle);
		boolean crew;

		if (riders && ae_bots_ut_waits_for_hail(bot_index))
		{
			tick->moving = FALSE;
			return;
		}
		boolean gunner = ae_bots_vehicle_gunner_coming(bot_index, state->vehicle_index) && tick->now < state->wait_until_tick;

		crew = riders || gunner;
		/* (the flag's carrier aboard: home now, no stop for crew) */
		if (crew && ae_bots_vehicle_drives_carrier(bot, bot_index))
			crew = FALSE;
		if (!crew)
			state->crew_stop_tick = 0;
		else
		{
			if (state->crew_stop_tick == 0)
			{
				state->crew_stop_tick = tick->now;
				if (ae_bots_events_on() && !riders)
					platform_log("bots: ev=drive_wait bot=%ld t=%ld reason=gunner hull %.2f", bot_index + 1, tick->now,
						(double)ae_bots_vehicle_hull(vehicle));
			}
			/* (1.0 rc2: a gunner on its way, or a human coming, is waited for longer, AE_BOTS_VEHICLE_GUNNER_STOP_TICKS) */
			if ((gunner || (riders && ae_ut_rider_human) ? ae_bots_vehicle_gunner_stop_left(state->crew_stop_tick, tick->now) :
				ae_bots_vehicle_crew_stop_left(state->crew_stop_tick, tick->now)) > 0)
			{
				tick->moving = FALSE;
				return;
			}
			/* (the stop's 5 s are up: it drives on, and waits for neither for a while) */
			if (ae_bots_events_on())
				platform_log("bots: ev=drive_wait bot=%ld t=%ld reason=crew_cap", bot_index + 1, tick->now);
			state->crew_stop_tick = 0;
			state->wait_until_tick = 0;
			ae_bots_ut_crew_rest(bot_index, tick->now);
		}
	}
	/* (the route from where the vehicle is: the walkable surfaces' path, searched from it, its points as waypoints) */
	if (!at_target && (!bot->path.valid || tick->now - state->drive_path_tick > AE_BOTS_VEHICLE_DRIVE_PATH_TICKS))
	{
		if (tick->now - bot->path_tick > TICKS_PER_SECOND / 3)
		{
			bots_search(bot, state->vehicle_index);
			state->drive_path_tick = tick->now;
		}
	}
	if (bot->path.valid && !at_target)
	{
		while (bot->path.step_index < bot->path.step_count &&
			bots_distance2d(&bot->path.steps[(long)bot->path.step_index].point, position) < AE_BOTS_VEHICLE_WAYPOINT_REACHED * speed_scale)
		{
			bot->path.step_index++;
		}
		if (bot->path.step_index < bot->path.step_count)
		{
			waypoint = bot->path.steps[(long)bot->path.step_index].point;
			if (bot->path.step_index + 1 < bot->path.step_count)
			{
				after = bot->path.steps[(long)bot->path.step_index + 1].point;
				have_after = TRUE;
			}
		}
		else
			bot->path.valid = FALSE;
		/* (PLANNED DRIVING: near a corner that is not sharp, the aim is the point after it, so the turn starts before the
		corner, ae_bots_drive_cut_corner) */
		if (have_after && ae_bots_drive_planned())
		{
			real in = (real)atan2(waypoint.y - position->y, waypoint.x - position->x);
			real out = (real)atan2(after.y - waypoint.y, after.x - waypoint.x);

			if (ae_bots_drive_cut_corner((float)(bots_distance2d(&waypoint, position) / speed_scale),
				(float)bots_angle_difference(out, in)))
			{
				waypoint = after;
				have_after = bot->path.step_index + 2 < bot->path.step_count;
				if (have_after)
					after = bot->path.steps[(long)bot->path.step_index + 2].point;
			}
		}
	}
	/* (BOT NAV, ae_bot_nav.h: a far goal is driven along the map's hand-placed routes, from the route point near the
	vehicle to the one nearest the goal; the search's path above takes over off the routes and after their end) */
	if (!at_target && ae_bot_nav_drive(bot_index, state->vehicle_class, position, &bot->goal_point, tick->now,
		ae_bots_events_on(), (boolean)(bot->path.valid ? bot->path_short : bot->path_failures > 0), &waypoint, &after, &have_after, &route_speed))
	{
		on_route = TRUE;
	}
	/* (the UT spike: an enemy on foot ahead, driven at and past, not to) */
	if (state->vehicle_class != AE_BOTS_VEHICLE_SCORPION && ae_bots_ut_charge(bot, tick, state, vehicle, heading, &waypoint))
		have_after = FALSE;
	/* (the UT spike: off the walls) */
	ae_bots_ut_wall_margin(bot, vehicle, state->vehicle_index, heading, &waypoint);
	/* (the UT spike: never through a teammate on foot) */
	spare = ae_bots_ut_spare(bot, tick, vehicle, &waypoint);
	if (spare)
		have_after = FALSE;
	/* (the UT spike: the route's next point indoors: a new goal, another way round) */
	/* (the check once a waypoint (review: nine rays per driver per tick)) */
	if (bots_distance2d(&waypoint, &state->checked_waypoint) > 1.0f)
	{
		state->checked_waypoint = waypoint;
		state->checked_open = ae_bots_vehicle_open_ground(&waypoint, FALSE);
	}
	if (bot->path.valid && tick->now - state->drive_goal_tick > 3 * TICKS_PER_SECOND && !state->checked_open)
	{
		state->drive_goal_valid = FALSE;
		bot->path.valid = FALSE;
		bot->goal_kind = _bots_goal_none;
		state->drive_goal_tick = tick->now;
		tick->moving = FALSE;
		return;
	}
	desired = (real)atan2(waypoint.y - position->y, waypoint.x - position->x);
	/* (SCENERY OBSTACLES: the aim round an obstacle the line to the waypoint cuts) */
	ae_bots_vehicle_dodge(bot_index, tick->now, position, &waypoint, ae_bots_route_radius(state->vehicle_index, BOTS_PATH_RADIUS),
		speed_scale, &desired);
	/* (the look-ahead: a hit is a sudden stop from speed; a rock, wall or machine inside the stopping reach turns the
	steering to the clearer side and brakes (owner 11-02: "they try to hit things")) */
	/* (a hit: a sudden stop from speed; counted with the look-ahead off too, for the A/B) */
	if (state->last_forward_speed > 6.0f && forward_speed < state->last_forward_speed * 0.4f &&
		tick->now - state->crash_tick > TICKS_PER_SECOND)
	{
		struct ae_bots_drive_hit hit;
		char hit_name[96];

		state->crash_tick = tick->now;
		state->crashes++;
		ae_bots_vehicle_hit_ahead(state->vehicle_index, vehicle, heading, &hit);
		ae_bots_drive_hit_name(&hit, hit_name, (int)sizeof hit_name);
		ae_bots_drive_spot_add(ae_bots_drive_spots.spot, &ae_bots_drive_spots.count, (float)position->x, (float)position->y,
			(float)position->z, AE_BOTS_DRIVE_CRASH, hit_name);
		if (ae_bots_events_on())
		{
			char context[320];

			ae_bots_drive_context(bot_index, tick->now, vehicle, state->last_forward_speed, &hit, context, (int)sizeof context);
			platform_log("bots: ev=drive_crash bot=%ld t=%ld class=%s speed %.1f -> %.1f ahead %.1f at (%.1f %.1f %.1f) %s",
				bot_index + 1, tick->now, ae_bots_vehicle_class_name(state->vehicle_class), state->last_forward_speed,
				forward_speed, state->probe_ahead, position->x, position->y, position->z, context);
		}
		/* (LEARNT WEDGES take crashes too: what it hit is learnt, ae_bots_drive_learn. Blood Gulch's Ghosts crashed three
		times in a game at one spot whose rock or lip lies under the look-ahead's rays (ahead: their whole reach)) */
		ae_bots_drive_learn(bot_index, tick->now, vehicle, state->vehicle_index, &hit, "crash");
	}
	if (ae_bots_vehicle_avoid_on())
	{
		real reach, blocked_under = 3.0f + (forward_speed > 0.0f ? forward_speed * 0.45f * speed_scale : 0.0f);

		ae_bots_vehicle_probe(state, vehicle, state->vehicle_index, heading, forward_speed, tick->now, &reach);
		if (tick->now >= state->reverse_until_tick && state->probe_ahead < blocked_under)
		{
			real side = state->probe_left >= state->probe_right ? 1.0f : -1.0f;

			/* (wedged again in a run: the other side to the one before, whichever looks clearer) */
			if (state->wedge_run >= 1 && tick->now - state->wedge_tick < AE_BOTS_VEHICLE_WEDGE_RUN_TICKS)
				side = (real)state->wedge_side;
			real urgency = 1.0f - state->probe_ahead / blocked_under;

			desired = heading + side * (0.5f + 0.7f * urgency);
			avoiding = TRUE;
			avoid_ahead = state->probe_ahead;
			/* (no clear side either: the planned driving crawls, AE_BOTS_DRIVE_CRAWL) */
			blocked = state->probe_left < blocked_under && state->probe_right < blocked_under;
		}
	}
	state->last_forward_speed = forward_speed;
	input.heading_error = (float)bots_angle_difference(desired, heading);
	input.waypoint_distance = (float)bots_distance2d(&waypoint, position);
	input.next_turn = have_after ? (float)bots_angle_difference((real)atan2(after.y - waypoint.y, after.x - waypoint.x), desired) : 0.0f;
	input.speed = (float)forward_speed;
	/* (stalled: the throttle open and the vehicle still a while) */
	if (speed < 0.5f && tick->now >= state->reverse_until_tick)
		state->stall_ticks++;
	else
		state->stall_ticks = 0;
	input.stalled = (float)state->stall_ticks / TICKS_PER_SECOND;
	input.speed_scale = (float)speed_scale;
	input.reversing = tick->now < state->reverse_until_tick ? (float)(state->reverse_until_tick - tick->now) / TICKS_PER_SECOND : 0.0f;
	input.planned = ae_bots_drive_planned();
	/* (a fight's target is driven at, not stopped at) */
	input.goal_distance = at_target ? 0.0f : (float)bots_distance2d(&bot->goal_point, position);
	input.top_speed = (float)ae_bots_vehicle_top_speed(vehicle);
	input.blocked = blocked;
	ae_bots_vehicle_drive(&input, &output);
	/* (BOT NAV: a route point's speed: the throttle no more than its share, off it when faster than that) */
	if (on_route && route_speed < 1.0f && output.reverse_for <= 0.0f && output.throttle > 0.0f)
	{
		if (route_speed <= 0.0f || forward_speed > route_speed * input.top_speed * 1.1f)
			output.throttle = 0.0f;
		else if (output.throttle > route_speed)
			output.throttle = (float)route_speed;
	}
	ae_bots_drive_stats_count(bot_index, tick->now, position, forward_speed, output.throttle, (boolean)(input.reversing > 0.0f),
		state->wedges);
	/* (THE RECORDER: a stretch stuck, the throttle open and the vehicle still, once AE_BOTS_DRIVE_STUCK_LINE_TICKS long: one
	ev=drive_stuck line and a drive spot; the next stretch after it moves again) */
	if (ae_bots_drive_stuck((float)forward_speed, output.throttle))
	{
		if (++state->stuck_run_ticks == AE_BOTS_DRIVE_STUCK_LINE_TICKS)
		{
			struct ae_bots_drive_hit hit;
			char hit_name[96];

			ae_bots_vehicle_hit_ahead(state->vehicle_index, vehicle, heading, &hit);
			ae_bots_drive_hit_name(&hit, hit_name, (int)sizeof hit_name);
			ae_bots_drive_spot_add(ae_bots_drive_spots.spot, &ae_bots_drive_spots.count, (float)position->x,
				(float)position->y, (float)position->z, AE_BOTS_DRIVE_STUCK, hit_name);
			if (ae_bots_events_on())
			{
				char context[320];

				ae_bots_drive_context(bot_index, tick->now, vehicle, forward_speed, &hit, context, (int)sizeof context);
				platform_log("bots: ev=drive_stuck bot=%ld t=%ld class=%s for %.1f s at (%.1f %.1f %.1f) %s", bot_index + 1,
					tick->now, ae_bots_vehicle_class_name(state->vehicle_class),
					(double)state->stuck_run_ticks / TICKS_PER_SECOND, position->x, position->y, position->z, context);
			}
		}
	}
	else
		state->stuck_run_ticks = 0;
	/* (backing out of a repeat wedge: the stern swings to the side whose turn it is, so a trap on one side is left by the other) */
	if (input.reversing > 0.0f && state->wedge_run >= 2)
		output.steer += (float)state->wedge_side * 0.6f;
	if (ae_bots_trace_level() > 0 && tick->now % TICKS_PER_SECOND == bot_index)
	{
		platform_log("bots: trace %ld bot %ld drives at (%.1f %.1f %.1f) speed %.1f heading %.0f to waypoint (%.1f %.1f) "
			"%.1f off, error %.0f, turn after %.0f, goal (%.1f %.1f) %.1f off, path %s %d/%d, stalled %.1f, reversing %.1f "
			"(%d times): throttle %.2f", tick->now, bot_index + 1, position->x, position->y, position->z, forward_speed,
			heading / BOTS_DEGREES, waypoint.x, waypoint.y, input.waypoint_distance, input.heading_error / BOTS_DEGREES,
			input.next_turn / BOTS_DEGREES, bot->goal_point.x, bot->goal_point.y, bots_distance2d(&bot->goal_point, position),
			bot->path.valid ? "yes" : "no", (int)bot->path.step_index, (int)bot->path.step_count, input.stalled,
			input.reversing, (int)state->reverses, output.throttle);
	}
	/* (close in on a hit and not stopping: off the throttle; nearly stopped against it: back off at once, not after the
	stall's second and a half) */
	if (avoiding && output.reverse_for <= 0.0f && output.throttle > -0.3f)
	{
		if (forward_speed > 3.0f && forward_speed * 0.45f * speed_scale > avoid_ahead)
			output.throttle = -0.3f;
		else if (avoid_ahead < 1.8f && forward_speed < 2.0f && state->stall_ticks >= TICKS_PER_SECOND / 3 &&
			tick->now >= state->reverse_until_tick)
		{
			output.throttle = -1.0f;
			output.reverse_for = 1.0f;
			early_reverse = TRUE;
		}
	}
	if (output.reverse_for > 0.0f)
	{
		state->wedges++;
		/* (wedges in a run, each within WEDGE_RUN_TICKS of the last: they all count towards giving up, early or stalled; a
		long time between them starts the count over; the next backs off to the other side) */
		if (tick->now - state->wedge_tick > AE_BOTS_VEHICLE_WEDGE_RUN_TICKS)
		{
			state->reverses = 0;
			state->wedge_run = 0;
		}
		state->wedge_tick = tick->now;
		state->wedge_run++;
		state->wedge_side = (short)-state->wedge_side;
		/* (PLANNED DRIVING: a repeat wedge in the run gives up the goal, not only the route, ae_bots_drive_new_goal; at_target: a
		fight's target is no goal to give up) */
		struct ae_bots_drive_hit hit;
		char hit_name[96];

		new_goal = ae_bots_drive_planned() && !at_target && ae_bots_drive_new_goal(state->wedge_run);
		ae_bots_vehicle_hit_ahead(state->vehicle_index, vehicle, heading, &hit);
		ae_bots_drive_hit_name(&hit, hit_name, (int)sizeof hit_name);
		ae_bots_drive_spot_add(ae_bots_drive_spots.spot, &ae_bots_drive_spots.count, (float)position->x, (float)position->y,
			(float)position->z, AE_BOTS_DRIVE_WEDGE, hit_name);
		if (ae_bots_events_on())
		{
			char context[320];

			ae_bots_drive_context(bot_index, tick->now, vehicle, forward_speed, &hit, context, (int)sizeof context);
			platform_log("bots: ev=drive_wedge bot=%ld t=%ld class=%s kind=%s ahead %.1f stalled %.1f run %d side %d at (%.1f %.1f %.1f) new_goal %d %s",
				bot_index + 1, tick->now, ae_bots_vehicle_class_name(state->vehicle_class), early_reverse ? "early" : "stalled",
				state->probe_ahead, input.stalled, (int)state->wedge_run, (int)state->wedge_side, position->x, position->y, position->z,
				(int)new_goal, context);
		}
		if (new_goal)
		{
			bot->goal_kind = _bots_goal_none;
			state->drive_goal_valid = FALSE;
		}
		state->reverse_until_tick = tick->now + (long)(output.reverse_for * TICKS_PER_SECOND);
		state->stall_ticks = 0;
		state->reverses++;
		bot->path.valid = FALSE;
		/* (what it wedged on: the scenery circle wider, or the piece it wedged on paid more for, from the second time) */
		ae_bots_drive_learn(bot_index, tick->now, vehicle, state->vehicle_index, &hit, "wedge");
	}
	/* (the UT spike: in a slide, gentler) */
	{
		real throttle = output.throttle, steer = output.steer;

		ae_bots_ut_traction(vehicle, heading, &throttle, &steer);
		output.throttle = (float)throttle;
		output.steer = (float)steer;
	}
	/* (a Scorpion in a fight: its aim stays on the target, and its throttle is the fight's) */
	if (state->vehicle_class == AE_BOTS_VEHICLE_SCORPION && tick->fighting && tick->now >= state->reverse_until_tick)
	{
		float throttle = ae_bots_tank_fight_throttle((float)tick->target_distance,
			(float)bots_angle_difference(fight_yaw, heading));

		tick->move_direction = bot->yaw;
		tick->moving = throttle != 0.0f;
		tick->throttle_scale = throttle;
		return;
	}
	/* (its facing is its steering, a third-person seat's aim: the vehicle turns towards it) */
	bot->yaw = bots_angle_difference(desired + output.steer, 0.0f);
	bot->pitch = 0.0f;
	tick->move_direction = bot->yaw;
	tick->moving = output.throttle != 0.0f;
	tick->throttle_scale = spare ? PIN(output.throttle, -0.5f, 0.5f) : output.throttle;
	/* (a Ghost's guns point where it goes: it fires only at a target ahead) */
	if (state->vehicle_class != AE_BOTS_VEHICLE_SCORPION && fabs(bots_angle_difference(fight_yaw, bot->yaw)) > 12.0f * BOTS_DEGREES)
		tick->flags &= ~(FLAG(_unit_control_weapon_primary_trigger_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit));
	(void)speed;
}

static void ae_bots_vehicle_ride(struct bots_bot *bot, long bot_index, struct bots_tick *tick,
	struct ae_bots_vehicle_bot *state, long vehicle_index)
{
	struct object_datum *vehicle = ae_bots_vehicle_get(vehicle_index);
	struct unit_datum *vehicle_unit = (struct unit_datum *)vehicle;
	struct ae_bots_ride ride;
	short behaviour = ae_bots_vehicle_behaviour(bot, bot_index);
	boolean has_driver, parked;
	real speed;
	int reason;

	if (!vehicle)
		return;
	/* (just in: its seat) */
	if (state->vehicle_index != vehicle_index)
	{
		state->vehicle_index = vehicle_index;
		state->seat_index = tick->unit->unit.parent_seat_index;
		state->seat = (short)ae_bots_vehicle_seat_role(vehicle_index, state->seat_index);
		if (state->seat == AE_BOTS_SEAT_NONE)
			state->seat = AE_BOTS_SEAT_PASSENGER;
		state->vehicle_class = ae_bots_vehicle_class(vehicle_index);
		speed = ae_bots_vehicle_speed(vehicle);
		/* (the drive counters: who gets in, and whether the vehicle was moving, in the driving mode of the moment) */
		ae_bots_drive_stats.mode[ae_bots_drive_planned() ? 1 : 0].boards++;
		if (speed > AE_BOTS_DRIVE_BOARD_MOVING)
			ae_bots_drive_stats.mode[ae_bots_drive_planned() ? 1 : 0].boards_moving++;
		if (ae_bots_events_on())
		{
			char extra[112];

			snprintf(extra, sizeof(extra), "seat=%s driver=%s wait=%.1f hull=%.2f speed=%.1f", ae_bots_vehicle_seat_name(state->seat), ae_bots_vehicle_driver_name(tick, vehicle_index),
				state->order_tick > 0 ? (double)(tick->now - state->order_tick) / TICKS_PER_SECOND : -1.0, (double)ae_bots_vehicle_hull(vehicle),
				(double)speed);
			ae_bots_event_line(bot_index, tick->now, "seat", -1, -1.0f, extra);
		}
		state->order_tick = 0;
		state->seated_tick = state->driver_tick = state->active_tick = tick->now;
		state->fight_tick = tick->now;
		state->away_ticks = 0;
		state->tipped_ticks = 0;
		state->leaving = AE_BOTS_LEAVE_STAY;
		state->kills = tick->player->statistics.kills[0];
		state->stall_ticks = 0;
		state->reverses = 0;
		state->reverse_until_tick = 0;
		state->wait_until_tick = tick->now + AE_BOTS_VEHICLE_WAIT_TICKS;
		state->crew_stop_tick = 0;
		state->fetch_since_tick = 0;
		/* (1.0 rc2: drivers drove off without a gunner: a driver whose vehicle's gunner seat is empty honks,
		GET IN, so a teammate bot near by goes for the gun, and the driver waits for it as above) */
		if (state->seat == AE_BOTS_SEAT_DRIVER && !ae_bots_vehicle_carrying(bot, bot_index) &&
			!ae_bots_vehicle_drives_carrier(bot, bot_index) && ae_bots_vehicle_gunner_seat_open(vehicle_index))
		{
			ae_horn_honk(vehicle_index);
			if (ae_bots_events_on())
				platform_log("bots: ev=drive_wait bot=%ld t=%ld reason=call_gunner", bot_index + 1, tick->now);
		}
		state->drive_path_tick = 0;
		state->drive_goal_valid = FALSE;
		state->target_vehicle_index = NONE;
		/* (all of the last ride's driving state: a checked waypoint, speed, probes, crash and wedge counts and the parking stop
		are the last vehicle's) */
		state->checked_waypoint.x = state->checked_waypoint.y = state->checked_waypoint.z = -1.0e9f;
		state->checked_open = FALSE;
		state->last_forward_speed = 0.0f;
		state->probe_tick = 0;
		state->probe_ahead = 100.0f;
		state->probe_left = state->probe_right = 100.0f;
		state->crash_tick = 0;
		state->parking_valid = FALSE;
		state->parking_index = NONE;
		state->drive_goal_tick = tick->now;
		state->wedge_tick = 0;
		state->wedge_run = 0;
		state->wedge_side = 1;
		/* (the seat's entrance was its goal: a goal of its own again, bots.c's or the objective's) */
		bot->goal_kind = _bots_goal_none;
		bot->path.valid = FALSE;
		ae_bots_vehicle_count_entry(bot_index, state->vehicle_class, state->seat);
	}
	speed = ae_bots_vehicle_speed(vehicle);
	has_driver = vehicle_unit->unit.driver_object_index != NONE;
	if (has_driver || state->seat == AE_BOTS_SEAT_DRIVER)
		state->driver_tick = tick->now;
	if (speed > AE_BOTS_VEHICLE_ACTIVE_SPEED)
		state->active_tick = tick->now;
	if (tick->fighting)
		state->fight_tick = tick->now;
	parked = tick->now - state->active_tick > TICKS_PER_SECOND;
	/* (away from its goal: the vehicle goes the other way) */
	if (bot->goal_kind != _bots_goal_none && speed > AE_BOTS_VEHICLE_ACTIVE_SPEED &&
		(vehicle->object.translational_velocity.i * (bot->goal_point.x - tick->position.x) +
			vehicle->object.translational_velocity.j * (bot->goal_point.y - tick->position.y)) < 0.0f)
	{
		state->away_ticks++;
	}
	else
		state->away_ticks = 0;
	if (tick->player->statistics.kills[0] > state->kills)
	{
		long kill;

		for (kill = state->kills; kill < tick->player->statistics.kills[0]; kill++)
			ae_bots_vehicle_count_kill(bot_index, state->seat);
	}
	state->kills = tick->player->statistics.kills[0];
	ae_bots_vehicle_count_tick(bot_index, state->seat, parked, tick->fighting, speed);

	csmemset(&ride, 0, sizeof(ride));
	ride.seat = state->seat;
	ride.alive = ae_bots_vehicle_alive(vehicle);
	state->tipped_ticks = ae_bots_vehicle_upright(vehicle) ? 0 : state->tipped_ticks + 1;
	ride.upright = state->tipped_ticks < TICKS_PER_SECOND;
	ride.seated = (float)(tick->now - state->seated_tick) / TICKS_PER_SECOND;
	ride.without_driver = (float)(tick->now - state->driver_tick) / TICKS_PER_SECOND;
	ride.parked = (float)(tick->now - state->active_tick) / TICKS_PER_SECOND;
	ride.since_fight = (float)(tick->now - state->fight_tick) / TICKS_PER_SECOND;
	ride.going_away = (float)state->away_ticks / TICKS_PER_SECOND;
	ride.under_fire = tick->now - bot->hurt_tick < TICKS_PER_SECOND * 3 / 2 && tick->object->object.shield_vitality < 0.4f;
	/* (the objective modes' goal; Slayer's gunner fights wherever it is driven) */
	ride.goal_distance = behaviour != AE_BOTS_FIGHT && bot->goal_kind != _bots_goal_none ?
		(float)bots_distance3d(&tick->position, &bot->goal_point) : -1.0f;
	/* (fetching a caller: there is no getting out for being near) */
	if (state->seat == AE_BOTS_SEAT_DRIVER && ae_bots_marks_riding(bot))
		ride.goal_distance = -1.0f;
	/* (after the flag's carrier: a moving goal, never 'there'; they stay in and run it down, owner 2026-10-30: driver and passenger got
	out 14 away and went after it on foot) */
	if (behaviour == AE_BOTS_CTF_RETURN && ae_bots_objective_bots[bot_index].own_flag_carried)
		ride.goal_distance = -1.0f;
	/* (a person rides with the driver: ae_bots_vehicle_leave keeps it at the wheel) */
	ride.person_aboard = state->seat == AE_BOTS_SEAT_DRIVER && ae_bots_vehicle_human_rides(state->vehicle_index);
	ride.holds_place = ae_bots_vehicle_holds_now(state, behaviour, tick->now);
	/* (a human at the wheel: it goes where they go, however long they wait to load up; a passenger on its way to the flag gets out for it
	at the flag; the gunner stays on the gun) */
	if (state->seat != AE_BOTS_SEAT_DRIVER && ae_bots_vehicle_human_drives(state->vehicle_index))
	{
		if (!(state->seat == AE_BOTS_SEAT_PASSENGER && behaviour == AE_BOTS_CTF_TAKE))
			ride.goal_distance = -1.0f;
		ride.parked = 0.0f;
	}
	ride.stationary = state->vehicle_class == AE_BOTS_VEHICLE_TURRET;
	/* (a rider hops off: the hull nearly gone; an enemy on foot close (the rider has no gun); a tank's rider sooner) */
	ride.tank = ae_bots_vehicle_avoid_on() && state->vehicle_class == AE_BOTS_VEHICLE_SCORPION;
	ride.dying = ae_bots_vehicle_avoid_on() && ae_bots_vehicle_hull(vehicle) < AE_BOTS_VEHICLE_DYING_BODY;
	if (ae_bots_vehicle_avoid_on() && tick->fighting && bot->target_player_index != NONE && tick->target_distance < AE_BOTS_VEHICLE_FOE_NEAR)
	{
		struct player_datum *foe = bots_target_player(bot);
		struct object_datum *foe_unit = foe && foe->unit_index != NONE ? object_get(foe->unit_index) : NULL;

		ride.foe_near = foe_unit && foe_unit->object.parent_object_index == NONE;
	}
	ride.patient_gunner = ae_bots_ut_on();
	reason = ae_bots_vehicle_leave(&ride);
	/* (the driver: at its objective's goal it gets out (the rules); at a roaming place, on to the next one; stuck
	past backing off, out) */
	if (reason == AE_BOTS_LEAVE_STAY && state->seat == AE_BOTS_SEAT_DRIVER)
	{
		if (state->reverses > AE_BOTS_VEHICLE_REVERSES)
			reason = AE_BOTS_LEAVE_STUCK;
	}
	/* (the UT spike: a teammate held the action button at its seat: its seat now) */
	if (reason == AE_BOTS_LEAVE_STAY && ae_bots_ut_give_seat(bot, tick, vehicle_index, state->seat_index))
		reason = AE_BOTS_LEAVE_HOLD;
	/* (no driving with the spike off: a driver's seat taken some other way is left) */
	if (state->seat == AE_BOTS_SEAT_DRIVER && !ae_bots_vehicle_drives_here() && reason == AE_BOTS_LEAVE_STAY && ride.seated >= 1.5f)
		reason = AE_BOTS_LEAVE_HOLD;
	/* (DEV MODE's dummy, seated by the seat command: it stays in its seat, and sits still) */
	if (ae_dev_dummy_flagged(bot_index))
		reason = AE_BOTS_LEAVE_STAY;

	/* a rider neither swaps, reloads, throws nor strikes (the chain gun has no grenade; a seat no blow) */
	tick->flags &= ~(FLAG(_unit_control_swap_weapons_bit) | FLAG(_unit_control_throw_grenade_bit) |
		FLAG(_unit_control_use_equipment_bit) | FLAG(_unit_control_jump_bit) | FLAG(_unit_control_crouch_modifier_bit));
	tick->action->desired_weapon_index = NONE;
	if (state->seat == AE_BOTS_SEAT_DRIVER && state->vehicle_class == AE_BOTS_VEHICLE_SCORPION)
		ae_bots_tank_fire(tick, state);
	if (state->seat == AE_BOTS_SEAT_DRIVER && ae_bots_vehicle_drives_here() && reason == AE_BOTS_LEAVE_STAY && !ae_dev_dummy_flagged(bot_index))
		ae_bots_vehicle_drive_tick(bot, bot_index, tick, state, vehicle);
	else
	{
		tick->moving = FALSE;
		if (!tick->fighting)
			ae_bots_vehicle_look_about(bot, tick, vehicle);
		else if (state->seat == AE_BOTS_SEAT_GUNNER)
			ae_bots_ut_gunner(bot, tick, state);
	}
	if (reason != AE_BOTS_LEAVE_STAY)
	{
		if (state->leaving == AE_BOTS_LEAVE_STAY)
		{
			state->leaving = reason;
			ae_bots_vehicle_count_exit(bot_index, state->vehicle_class, reason, ride.seated);
			if (reason == AE_BOTS_LEAVE_STUCK && state->seat == AE_BOTS_SEAT_DRIVER)
				ae_bots_vehicle_dud_note(tick, state->vehicle_index);
			if (ae_bots_events_on())
			{
				char extra[170];

				snprintf(extra, sizeof(extra), "reason=%s seat=%s driver=%s seated=%.1f goal=%.1f parked=%.1f no_driver=%.1f going_away=%.1f hull=%.2f",
					ae_bots_vehicle_leave_name(reason), ae_bots_vehicle_seat_name(state->seat), ae_bots_vehicle_driver_name(tick, state->vehicle_index),
					(double)ride.seated, (double)ride.goal_distance, (double)ride.parked, (double)ride.without_driver, (double)ride.going_away,
					(double)ae_bots_vehicle_hull(vehicle));
				ae_bots_event_line(bot_index, tick->now, "seat_leave", -1, -1.0f, extra);
			}
		}
		tick->moving = FALSE;
		if (state->press_tick != tick->now - 1)
		{
			tick->flags |= FLAG(_unit_control_action_bit);
			state->press_tick = tick->now;
		}
	}
}

void ae_bots_vehicle_origin(struct bots_tick *tick)
{
	if (tick->object && tick->object->object.parent_object_index != NONE)
		ae_bots_vehicle_world_point(tick->player->unit_index, &tick->position);
}

void ae_bots_vehicle_weapon(struct bots_bot *bot, struct bots_tick *tick)
{
	struct unit_datum *vehicle;
	long weapon_index;

	(void)bot;
	if (!tick->object || tick->object->object.parent_object_index == NONE)
		return;
	vehicle = (struct unit_datum *)ae_bots_vehicle_get(tick->object->object.parent_object_index);
	/* (its seat drives the vehicle's gun: the gunner's, a Ghost's driver) */
	if (!vehicle || vehicle->unit.gunner_object_index != tick->player->unit_index)
		return;
	weapon_index = bots_current_weapon(vehicle);
	if (weapon_index != NONE)
		tick->weapon_index = weapon_index;
}

void ae_bots_vehicle_move(struct bots_bot *bot, long bot_index, struct bots_tick *tick)
{
	struct ae_bots_vehicle_bot *state;
	long parent;

	if (bot_index < 0 || bot_index >= BOTS_BRAINS || !tick->unit)
		return;
	ae_bots_ut_slot(bot, bot_index);
	ae_bots_vehicle_report();
	state = ae_bots_vehicle_state(bot, bot_index);
	parent = tick->object->object.parent_object_index;
	if (parent != NONE && ae_bots_vehicle_get(parent))
	{
		ae_bots_vehicle_ride(bot, bot_index, tick, state, parent);
		return;
	}
	/* (out: its ride over, the vehicle left alone a moment) */
	if (state->vehicle_index != NONE)
	{
		/* (put out by the game: the vehicle wrecked, or flipped and its riders thrown) */
		state->left_vehicle_index = state->vehicle_index;
		state->left_until_tick = tick->now + (state->leaving == AE_BOTS_LEAVE_NO_DRIVER || state->leaving == AE_BOTS_LEAVE_PARKED ?
			AE_BOTS_VEHICLE_LEFT_IDLE_TICKS : AE_BOTS_VEHICLE_LEFT_TICKS);
		if (state->leaving == AE_BOTS_LEAVE_STAY)
		{
			struct object_datum *vehicle = ae_bots_vehicle_get(state->vehicle_index);

			ae_bots_vehicle_count_exit(bot_index, state->vehicle_class,
				vehicle && ae_bots_vehicle_alive(vehicle) && !ae_bots_vehicle_upright(vehicle) ? AE_BOTS_LEAVE_FLIPPED :
				AE_BOTS_LEAVE_WRECKED, (real)(tick->now - state->seated_tick) / TICKS_PER_SECOND);
		}
		/* (the UT spike: an upturned vehicle it was in, alive: it goes back to flip it once the fight is over) */
		{
			struct object_datum *left = ae_bots_vehicle_get(state->vehicle_index);

			if (left && ae_bots_vehicle_alive(left) && !ae_bots_vehicle_upright(left))
				ae_bots_ut_flipped(bot, state->vehicle_index, tick->now);
		}
		state->vehicle_index = NONE;
		bot->path.valid = FALSE;
		bot->goal_kind = _bots_goal_none;
	}
	if (!ae_bots_vehicle_setting())
	{
		state->target_vehicle_index = NONE;
		return;
	}
	if (ae_bots_ut_flip_move(bot, bot_index, tick, state))
		return;
	/* (called again: the time to walk there starts over; called by another: there instead) */
	if (state->target_vehicle_index != NONE)
	{
		long called = ae_bots_vehicle_called(bot, tick);

		if (called == state->target_vehicle_index)
		{
			state->target_tick = tick->now;
			state->called_tick = tick->now;
		}
		else if (called != NONE && state->called_tick != tick->now && tick->now - state->called_tick >= AE_BOTS_VEHICLE_CALLED_TICKS)
			state->target_vehicle_index = NONE;
		/* (a seat of its own choosing, taken before its leader's FOLLOW or REGROUP: let go, the squad comes first) */
		else if (state->called_tick < state->order_tick &&
			ae_bots_fireteam_tether_stands(bot, bot_index, bot->player_index, ae_fireteam_of_brain(bot_index)))
		{
			ae_bots_vehicle_drop_target(bot, state, tick->now);
			ae_bots_why(bot_index, "my squad's order holds me to the leader, not that vehicle");
		}
	}
	if (state->target_vehicle_index == NONE && tick->now >= state->next_look_tick)
	{
		state->next_look_tick = tick->now + AE_BOTS_VEHICLE_LOOK_TICKS;
		ae_bots_vehicle_look(bot, bot_index, tick, state);
		if (state->target_vehicle_index != NONE)
		{
			state->order_tick = tick->now;
			if (ae_bots_events_on())
			{
				char extra[96];
				struct object_datum *ordered = object_get(state->target_vehicle_index);
				boolean called = state->called_tick == tick->now;

				snprintf(extra, sizeof(extra), "kind=%s seat=%s far=%.1f hull=%.2f", !called ? "own" :
					ae_horn_recent(tick->unit->object.owner_team_index, &tick->position, AE_BOTS_VEHICLE_CALL_REACH) == state->target_vehicle_index ? "honk" : "squad",
					ae_bots_vehicle_seat_name(state->target_seat),
					(double)bots_distance3d(&ordered->object.position, &tick->position), (double)ae_bots_vehicle_hull(ordered));
				ae_bots_event_line(bot_index, tick->now, "seat_order", -1, -1.0f, extra);
			}
		}
	}
	if (state->target_vehicle_index != NONE)
		ae_bots_vehicle_board(bot, bot_index, tick, state);
}

/* THREATS (ae_bots_combat_rules.h): bots_target_score's ask */
static boolean ae_bots_vehicle_on_gun(struct unit_datum const *unit, short role)
{
	long vehicle = unit->object.parent_object_index;

	return vehicle != NONE && (short)ae_bots_vehicle_seat_role(vehicle, unit->unit.parent_seat_index) == role;
}

static void ae_bots_vehicle_threat_view(struct player_datum *player, struct player_datum *other, long player_index, real distance,
	struct ae_bots_threat_view *out)
{
	struct unit_datum *unit = unit_get(other->unit_index);
	struct ae_bots_objective_snapshot const *snapshot = ae_bots_objective_snapshot();
	struct ae_bots_threat_view view;
	long weapon = bots_current_weapon(unit);
	real_vector3d to_bot;
	real_point3d const *self = &object_get(player->unit_index)->object.position;

	view.level = ae_bots_level_of_skill(bots_globals.skill);
	view.on_gun = ae_bots_vehicle_on_gun(unit, AE_BOTS_SEAT_GUNNER);
	view.self_on_gun = ae_bots_vehicle_on_gun(unit_get(player->unit_index), AE_BOTS_SEAT_GUNNER);
	view.carries_objective = snapshot && ae_bots_objective_player_carries(snapshot, player_index);
	view.power_weapon = weapon != NONE && bots_weapon_value(weapon_get(weapon)->definition_index) >= 8;
	view.driving = ae_bots_vehicle_on_gun(unit, AE_BOTS_SEAT_DRIVER);
	to_bot.i = self->x - unit->object.position.x;
	to_bot.j = self->y - unit->object.position.y;
	to_bot.k = self->z - unit->object.position.z;
	view.aiming_at_me = distance > 0.5f &&
		(to_bot.i * unit->unit.aiming_vector.i + to_bot.j * unit->unit.aiming_vector.j + to_bot.k * unit->unit.aiming_vector.k) / distance > 0.97f;
	*out = view;
}

static real ae_bots_fight_threat_score(struct bots_bot *bot, struct player_datum *player, struct player_datum *other,
	long player_index, real distance)
{
	struct ae_bots_threat_view view;

	ae_bots_vehicle_threat_view(player, other, player_index, distance, &view);
	/* (FOCUS FIRE: an enemy a teammate hurt lately) */
	return ae_bots_objective_bounty(other, player_index) + ae_bots_combat_threat_score(&view) + ae_bots_combat_focus_score(view.level,
		ae_bots_focus_ticks_since(bot, player_index), game_time_get() - bot->hurt_tick < TICKS_PER_SECOND * 2,
		ae_bots_falls_hurt_by((long)(bot - bots_globals.bots), player_index, TICKS_PER_SECOND * 2));
}

/* (the log) the target changed: what ranked it */
static void ae_bots_vehicle_threat_note(struct bots_bot *bot, struct bots_tick *tick, long target)
{
	static long last[BOTS_BRAINS];
	long bot_index = (long)(bot - bots_globals.bots);
	struct player_datum *other;
	struct ae_bots_threat_view view;
	char extra[96];
	real distance;

	if (!ae_bots_events_on() || bot_index < 0 || bot_index >= BOTS_BRAINS || last[bot_index] == target + 1 ||
		(other = player_try_and_get(target)) == NULL || other->unit_index == NONE)
	{
		return;
	}
	last[bot_index] = target + 1;
	distance = bots_distance3d(&object_get(other->unit_index)->object.position, &tick->position);
	ae_bots_vehicle_threat_view(tick->player, other, target, distance, &view);
	snprintf(extra, sizeof(extra), "gun=%d self_gun=%d carrier=%d aiming=%d power=%d driving=%d score=%.1f", view.on_gun != 0, view.self_on_gun != 0,
		view.carries_objective != 0, view.aiming_at_me != 0, view.power_weapon != 0, view.driving != 0, (double)ae_bots_combat_threat_score(&view));
	ae_bots_event_line(bot_index, tick->now, "threat", ae_bots_event_absolute(target), distance, extra);
}

/* (the log, ev=pos) what the bot is about */
static void ae_bots_events_role(struct bots_bot *bot, long bot_index, struct bots_tick *tick, char *text, size_t size)
{
	struct ae_bots_vehicle_bot const *state = &ae_bots_vehicle_bots[bot_index];
	long human = ae_bots_team_wingman_of(bot);
	long weapon = bots_current_weapon(tick->unit);
	char const *name = weapon != NONE ? tag_get_name(weapon_get(weapon)->definition_index) : NULL;
	char const *last = name ? strrchr(name, '\\') : NULL;
	char held[32], other[32];
	size_t index;
	short slot;

	snprintf(held, sizeof(held), "%s", last ? last + 1 : name ? name : "none");
	/* (the weapon it carries besides: what it can swap to, and what a pickup may drop) */
	snprintf(other, sizeof(other), "none");
	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
	{
		long carried = tick->unit->unit.weapon_object_indices[slot];
		char const *carried_name;

		if (carried == NONE || carried == weapon)
			continue;
		carried_name = tag_get_name(weapon_get(carried)->definition_index);
		last = carried_name ? strrchr(carried_name, '\\') : NULL;
		snprintf(other, sizeof(other), "%s", last ? last + 1 : carried_name ? carried_name : "none");
		break;
	}
	for (index = 0; held[index]; index++)
	{
		if (held[index] == ' ')
			held[index] = '_';
	}
	for (index = 0; other[index]; index++)
	{
		if (other[index] == ' ')
			other[index] = '_';
	}
	snprintf(text, size, " job=%s crew=%d route=%s with=%ld seat=%s weapon=%s other=%s",
		ae_bots_behaviour_name(ae_bots_objective_bots[bot_index].behaviour),
		ae_squads.bots[bot_index].crew, ae_squads.bots[bot_index].active ? ae_squads_kind_names[ae_squads.bots[bot_index].kind] : "none",
		ae_bots_event_absolute(human), tick->unit->object.parent_object_index != NONE ? ae_bots_vehicle_seat_name(state->seat) : "none", held,
		other);
}

static boolean ae_bots_fight_threat_noticed(struct player_datum const *other, real distance)
{
	return distance <= AE_BOTS_COMBAT_THREAT_NOTICE && ae_bots_level_of_skill(bots_globals.skill) >= AE_BOTS_LEVEL_NORMAL &&
		ae_bots_vehicle_on_gun(unit_get(other->unit_index), AE_BOTS_SEAT_GUNNER);
}
