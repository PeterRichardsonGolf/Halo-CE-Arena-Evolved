/*
AE_BOTS_VEHICLE_RULES.C

The bots' seats, leaving and driving (ae_bots_vehicle_rules.h): pure numbers,
tuned by box games (the vehicle report's numbers).
*/

#include "ae_bots_vehicle_rules.h"

#include <math.h>
#include <ctype.h>
#include <string.h>

/* whether the name holds the word (letters' case aside) */
static int name_has(char const *name, char const *word)
{
	size_t length = strlen(word);

	for (; *name; name++)
	{
		size_t index;

		for (index = 0; index < length; index++)
		{
			if (!name[index] || tolower((unsigned char)name[index]) != word[index])
				break;
		}
		if (index == length)
			return 1;
	}
	return 0;
}

long ae_bots_vehicle_sight_ignore_of(long unit_index, long ultimate_parent_index)
{
	return ultimate_parent_index != -1 ? ultimate_parent_index : unit_index;
}

int ae_bots_vehicle_class_of_name(char const *tag_name)
{
	if (!tag_name)
		return AE_BOTS_VEHICLE_OTHER;
	if (name_has(tag_name, "turret"))
		return AE_BOTS_VEHICLE_TURRET;
	if (name_has(tag_name, "banshee"))
		return AE_BOTS_VEHICLE_BANSHEE;
	if (name_has(tag_name, "scorpion"))
		return AE_BOTS_VEHICLE_SCORPION;
	if (name_has(tag_name, "ghost"))
		return AE_BOTS_VEHICLE_GHOST;
	if (name_has(tag_name, "rwarthog") || name_has(tag_name, "rocket"))
		return AE_BOTS_VEHICLE_ROCKET_WARTHOG;
	if (name_has(tag_name, "warthog") || name_has(tag_name, "hog"))
		return AE_BOTS_VEHICLE_WARTHOG;
	return AE_BOTS_VEHICLE_OTHER;
}

int ae_bots_vehicle_seat_kind(int vehicle_class, int driver_flag, int gunner_flag)
{
	switch (vehicle_class)
	{
	case AE_BOTS_VEHICLE_BANSHEE:
		return AE_BOTS_SEAT_NONE;
	case AE_BOTS_VEHICLE_SCORPION:
		/* (its one gun is its driver's; the others ride on it) */
		return driver_flag ? AE_BOTS_SEAT_DRIVER : AE_BOTS_SEAT_PASSENGER;
	case AE_BOTS_VEHICLE_TURRET:
		return AE_BOTS_SEAT_GUNNER;
	default:
		break;
	}
	if (driver_flag)
		return AE_BOTS_SEAT_DRIVER;
	if (gunner_flag)
		return AE_BOTS_SEAT_GUNNER;
	return AE_BOTS_SEAT_PASSENGER;
}

int ae_bots_vehicle_hull_low(float body_vitality)
{
	return body_vitality < AE_BOTS_VEHICLE_HULL_LOW;
}

float ae_bots_vehicle_speed_scale(int vehicle_class, float top_speed_per_tick)
{
	float scale;

	if (vehicle_class != AE_BOTS_VEHICLE_GHOST || !(top_speed_per_tick > AE_BOTS_GHOST_STOCK_SPEED))
		return 1.0f;
	scale = top_speed_per_tick / AE_BOTS_GHOST_STOCK_SPEED;
	return scale > 2.0f ? 2.0f : scale;
}

int ae_bots_vehicle_hail_holds(float hailer_distance, int fighting, float waited)
{
	return !fighting && hailer_distance >= 0.0f && hailer_distance < AE_BOTS_VEHICLE_HAIL_NEAR && waited < AE_BOTS_VEHICLE_HAIL_WAIT_MAX;
}

int ae_bots_vehicle_crew_coming(float dx, float dy, float vx, float vy, int bot, int going_for_it)
{
	float distance = (float)sqrt(dx * dx + dy * dy), speed, toward;

	if (bot && !going_for_it)
		return 0;
	if (distance < AE_BOTS_VEHICLE_CREW_AT)
		return 1;
	if (distance > (bot ? AE_BOTS_VEHICLE_CREW_NEAR : AE_BOTS_VEHICLE_CREW_NEAR_HUMAN))
		return 0;
	speed = (float)sqrt(vx * vx + vy * vy);
	toward = (vx * dx + vy * dy) / distance;
	return toward >= AE_BOTS_VEHICLE_CREW_PACE && toward >= AE_BOTS_VEHICLE_CREW_CONE * speed;
}

long ae_bots_vehicle_crew_stop_left(long stop_tick, long now)
{
	if (stop_tick == 0)
		return AE_BOTS_VEHICLE_CREW_STOP_TICKS;
	return stop_tick + AE_BOTS_VEHICLE_CREW_STOP_TICKS - now;
}

long ae_bots_vehicle_gunner_stop_left(long stop_tick, long now)
{
	if (stop_tick == 0)
		return AE_BOTS_VEHICLE_GUNNER_STOP_TICKS;
	return stop_tick + AE_BOTS_VEHICLE_GUNNER_STOP_TICKS - now;
}

float ae_bots_vehicle_seat_score(struct ae_bots_vehicle_situation const *situation, struct ae_bots_seat_offer const *offer)
{
	float near, notice;

	if (!situation || !offer || offer->seat <= AE_BOTS_SEAT_NONE || offer->seat >= AE_BOTS_SEAT_KINDS ||
		!offer->alive || !offer->upright || offer->enemy_aboard || offer->driver == AE_BOTS_DRIVER_ENEMY ||
		offer->reserved || offer->recently_left || offer->hull_low || offer->dud)
	{
		return 0.0f;
	}
	/* (out of notice, or too fast to board) */
	notice = offer->driver == AE_BOTS_DRIVER_TEAMMATE ? AE_BOTS_VEHICLE_NOTICE_DRIVEN :
		offer->seat == AE_BOTS_SEAT_DRIVER ? AE_BOTS_VEHICLE_NOTICE_DRIVE : AE_BOTS_VEHICLE_NOTICE;
	if (!(offer->distance >= 0.0f && offer->distance <= notice) || !(offer->speed <= AE_BOTS_VEHICLE_ENTER_SPEED))
		return 0.0f;
	/* (a defender, the hill's holder stay; a fight it is winning goes on) */
	if (situation->holds_place || (situation->fighting && situation->winning))
		return 0.0f;
	near = 1.0f - offer->distance / (notice * 2.0f);
	switch (offer->seat)
	{
	case AE_BOTS_SEAT_GUNNER:
	{
		int on_way;

		/* (a trigger pull drops the flag or the ball) */
		if (situation->carrying)
			return 0.0f;
		/* (a teammate's gun, unless its goal is at hand: it would only get out again, 5 of 6 gunners after 1.5 s, Blood Gulch 10-30) */
		if (offer->driver == AE_BOTS_DRIVER_TEAMMATE)
			return !situation->fighting && situation->goal_distance >= 0.0f && situation->goal_distance < 8.0f ? 0.0f : 0.9f * near;
		/* (on its way; or near while it loses a fight: a gun's seat, whatever its way) */
		on_way = situation->fighting || (offer->off_route >= 0.0f ? offer->off_route <= AE_BOTS_VEHICLE_OFF_ROUTE :
			offer->distance <= AE_BOTS_VEHICLE_NEAR_NO_GOAL);
		if (!on_way)
			return 0.0f;
		return (offer->vehicle_class == AE_BOTS_VEHICLE_TURRET ? 0.5f : 0.6f) * near;
	}
	case AE_BOTS_SEAT_PASSENGER:
		/* (a ride with a teammate, to a goal not close by) */
		if (offer->driver != AE_BOTS_DRIVER_TEAMMATE)
			return 0.0f;
		if (situation->goal_distance >= 0.0f && situation->goal_distance < 12.0f)
			return 0.0f;
		return (situation->carrying ? 0.95f : 0.7f) * near;
	case AE_BOTS_SEAT_DRIVER:
		if (situation->carrying || !situation->may_drive || offer->driver != AE_BOTS_DRIVER_NONE)
			return 0.0f;
		/* (a tank: its own valuation: a long objective trip over open ground, not a short or indoor one, below a light vehicle) */
		if (offer->vehicle_class == AE_BOTS_VEHICLE_SCORPION)
		{
			/* (0.7.8, owner: tanks in Slayer too: a roamer out of a fight takes a tank on open ground; the driver picks a far place
			itself, as with a light vehicle, at the tank's lower score) */
			if (situation->roams && !situation->fighting)
				return offer->open_route ? AE_BOTS_TANK_DRIVE_SCORE * near : 0.0f;
			if (situation->roams || situation->fighting || !offer->open_route ||
				!(situation->goal_distance >= AE_BOTS_TANK_DRIVE_GOAL) || !(offer->detour >= 0.0f) ||
				offer->detour > AE_BOTS_TANK_DRIVE_DETOUR * situation->goal_distance + 8.0f)
			{
				return 0.0f;
			}
			return AE_BOTS_TANK_DRIVE_SCORE * near;
		}
		if (offer->vehicle_class != AE_BOTS_VEHICLE_WARTHOG && offer->vehicle_class != AE_BOTS_VEHICLE_ROCKET_WARTHOG &&
			offer->vehicle_class != AE_BOTS_VEHICLE_GHOST)
		{
			return 0.0f;
		}
		/* (roaming, out of a fight: the wheel is its goal; the driver picks a far place itself) */
		if (situation->roams && !situation->fighting)
			return 0.65f * near;
		if (!(situation->goal_distance >= AE_BOTS_VEHICLE_DRIVE_GOAL) || !(offer->detour >= 0.0f) ||
			offer->detour > AE_BOTS_VEHICLE_DRIVE_DETOUR * situation->goal_distance + 8.0f)
		{
			return 0.0f;
		}
		return 0.65f * near;
	default:
		return 0.0f;
	}
}

int ae_bots_vehicle_leave(struct ae_bots_ride const *ride)
{
	if (!ride)
		return AE_BOTS_LEAVE_STAY;
	if (!ride->alive)
		return AE_BOTS_LEAVE_WRECKED;
	if (!ride->upright)
		return AE_BOTS_LEAVE_FLIPPED;
	/* (a moment in the seat first: no in and out) */
	if (!(ride->seated >= 1.5f))
		return AE_BOTS_LEAVE_STAY;
	if (ride->holds_place)
		return AE_BOTS_LEAVE_HOLD;
	if (ride->seat == AE_BOTS_SEAT_DRIVER && ride->person_aboard)
		return ride->dying && ride->parked >= AE_BOTS_VEHICLE_DYING_PARKED ? AE_BOTS_LEAVE_DYING : AE_BOTS_LEAVE_STAY;
	if (ride->stationary)
		return ride->seated >= 8.0f && ride->since_fight >= 8.0f ? AE_BOTS_LEAVE_PARKED : AE_BOTS_LEAVE_STAY;
	/* (a driver or gunner of a dying hull that stands: out under the guns, not a still target to its death (review 11-05: a
	driver sat in its Warthog until it died); a rider's own rule is below) */
	if (ride->dying && ride->parked >= AE_BOTS_VEHICLE_DYING_PARKED && ride->seat != AE_BOTS_SEAT_PASSENGER)
		return AE_BOTS_LEAVE_DYING;
	switch (ride->seat)
	{
	case AE_BOTS_SEAT_GUNNER:
		/* (no one at the wheel and losing the fight in the seat: out and on foot, not a still target) */
		if (ride->without_driver >= AE_BOTS_VEHICLE_EXPOSED_GUN && ride->under_fire)
			return AE_BOTS_LEAVE_NO_DRIVER;
		/* (owner 10-25, UT spike: "gunners shouldn't ditch so fast if the driver is slightly idle unless it is for a
		flag run all together": 12 s with no driver, and with a driver at the wheel a 45 s stop with no fight for 10 s;
		an objective's goal reached still lets them all out together, below) */
		if (!ride->patient_gunner)
		{
			if (ride->without_driver >= 8.0f && ride->since_fight >= 3.0f)
				return AE_BOTS_LEAVE_NO_DRIVER;
			break;
		}
		if (ride->without_driver >= 12.0f && ride->since_fight >= 3.0f)
			return AE_BOTS_LEAVE_NO_DRIVER;
		if (ride->without_driver < 1.0f)
		{
			if (ride->parked >= 45.0f && ride->since_fight >= 10.0f)
				return AE_BOTS_LEAVE_PARKED;
			if (ride->goal_distance >= 0.0f && ride->goal_distance < 8.0f)
				return AE_BOTS_LEAVE_THERE;
			return AE_BOTS_LEAVE_STAY;
		}
		break;
	case AE_BOTS_SEAT_PASSENGER:
		/* (out with the driver) */
		if (ride->without_driver >= 0.3f)
			return AE_BOTS_LEAVE_NO_DRIVER;
		/* (a rider has no gun: the hull nearly gone, or an enemy close on foot, it hops off and fights on foot) */
		if (ride->dying)
			return AE_BOTS_LEAVE_DYING;
		if (ride->foe_near)
			return AE_BOTS_LEAVE_FOE;
		if (ride->parked >= (ride->tank ? 2.5f : 4.0f))
			return AE_BOTS_LEAVE_PARKED;
		/* (a tank's rider hops off a little before the goal: the tank stops short of it) */
		if (ride->tank && ride->goal_distance >= 0.0f && ride->goal_distance < 14.0f)
			return AE_BOTS_LEAVE_THERE;
		break;
	default:
		break;
	}
	/* ('exit an inactive vehicle': 15 seconds standing) */
	if (ride->parked >= 15.0f && ride->since_fight >= 2.0f)
		return AE_BOTS_LEAVE_PARKED;
	if (ride->goal_distance >= 0.0f)
	{
		if (ride->goal_distance < 8.0f)
			return AE_BOTS_LEAVE_THERE;
		/* (a driver's way bends round rocks and backs off walls: 12 of 15 drivers got out on the 3 s a passenger had, Blood Gulch 10-30) */
		if (ride->goal_distance > 15.0f && ride->going_away >= (ride->seat == AE_BOTS_SEAT_DRIVER ? 12.0f : 6.0f))
			return AE_BOTS_LEAVE_AWAY;
	}
	return AE_BOTS_LEAVE_STAY;
}

char const *ae_bots_vehicle_leave_name(int reason)
{
	static char const *const names[AE_BOTS_LEAVE_REASONS] =
	{
		"stays", "wrecked", "flipped", "no driver", "parked", "there", "away from its goal", "holds a place", "stuck", "enemy close", "about to die",
	};

	return reason >= 0 && reason < AE_BOTS_LEAVE_REASONS ? names[reason] : "?";
}

char const *ae_bots_vehicle_seat_name(int seat)
{
	static char const *const names[AE_BOTS_SEAT_KINDS] = { "no", "driver", "gunner", "passenger" };

	return seat >= 0 && seat < AE_BOTS_SEAT_KINDS ? names[seat] : "?";
}

char const *ae_bots_vehicle_class_name(int vehicle_class)
{
	static char const *const names[AE_BOTS_VEHICLE_CLASSES] =
	{
		"vehicle", "warthog", "rocket warthog", "ghost", "scorpion", "banshee", "gun turret",
	};

	return vehicle_class >= 0 && vehicle_class < AE_BOTS_VEHICLE_CLASSES ? names[vehicle_class] : "?";
}

void ae_bots_tank_guns(float distance, int *cannon, int *chain_gun)
{
	*cannon = distance >= AE_BOTS_TANK_SHELL_LEAST && distance <= AE_BOTS_TANK_SHELL_MOST;
	*chain_gun = distance <= AE_BOTS_TANK_CHAIN_MOST;
}

float ae_bots_tank_fight_throttle(float distance, float off_hull)
{
	float off = off_hull < 0.0f ? -off_hull : off_hull;

	/* (too near for the shell: back away, the hull still turning to the aim) */
	if (distance < AE_BOTS_TANK_BACK_OFF)
		return -AE_BOTS_TANK_CREEP;
	/* (past the shell's reach: on towards it; turned away: stand, the hull only turns on the move, the turret does not need it) */
	if (off > AE_BOTS_TANK_CREEP_OFF_HULL)
		return 0.0f;
	if (distance > AE_BOTS_TANK_SHELL_MOST)
		return 1.0f;
	return distance > AE_BOTS_TANK_HOLD ? AE_BOTS_TANK_CREEP : 0.0f;
}

float ae_bots_drive_wanted_share(float heading_error, float waypoint_distance, float next_turn, float goal_distance)
{
	float error = heading_error < 0.0f ? -heading_error : heading_error;
	float turn = next_turn < 0.0f ? -next_turn : next_turn;
	float share = error < AE_BOTS_DRIVE_AIM_STRAIGHT ? 1.0f : error < AE_BOTS_DRIVE_AIM_WIDE ? AE_BOTS_DRIVE_AIM_TURN :
		AE_BOTS_DRIVE_AIM_SHARP;

	if (turn > AE_BOTS_DRIVE_CORNER_LEAST_TURN && waypoint_distance >= 0.0f && waypoint_distance < AE_BOTS_DRIVE_CORNER_REACH)
	{
		float a = turn / 3.14159265f > 1.0f ? 1.0f : turn / 3.14159265f;
		float slowest = (1.0f - a) * (1.0f - a) * (1.0f - AE_BOTS_DRIVE_CORNER_SLOWEST) + AE_BOTS_DRIVE_CORNER_SLOWEST;
		float closeness = waypoint_distance / AE_BOTS_DRIVE_CORNER_REACH;
		float corner = slowest + (1.0f - slowest) * closeness * closeness;

		if (corner < share)
			share = corner;
	}
	if (goal_distance > 0.0f && goal_distance < AE_BOTS_DRIVE_GOAL_REACH)
	{
		float goal = AE_BOTS_DRIVE_GOAL_SLOWEST + (1.0f - AE_BOTS_DRIVE_GOAL_SLOWEST) * goal_distance / AE_BOTS_DRIVE_GOAL_REACH;

		if (goal < share)
			share = goal;
	}
	return share;
}

int ae_bots_drive_cut_corner(float waypoint_distance, float next_turn)
{
	float turn = next_turn < 0.0f ? -next_turn : next_turn;

	return waypoint_distance >= 0.0f && waypoint_distance < AE_BOTS_DRIVE_CUT_REACH && turn < AE_BOTS_DRIVE_CUT_SHARP;
}

int ae_bots_drive_new_goal(int wedge_run)
{
	return wedge_run >= AE_BOTS_DRIVE_NEW_GOAL_RUN;
}

int ae_bots_drive_bump(float previous_speed, float speed, float throttle)
{
	return throttle >= 0.0f && previous_speed > AE_BOTS_DRIVE_BUMP_FROM && speed < previous_speed * (1.0f - AE_BOTS_DRIVE_BUMP_FALL);
}

int ae_bots_drive_stuck(float speed, float throttle)
{
	float moving = speed < 0.0f ? -speed : speed;
	float pressed = throttle < 0.0f ? -throttle : throttle;

	return pressed >= AE_BOTS_DRIVE_STUCK_THROTTLE && moving < AE_BOTS_DRIVE_STUCK_SPEED;
}

void ae_bots_vehicle_drive(struct ae_bots_drive_input const *input, struct ae_bots_drive_output *output)
{
	float error, scale, speed, waypoint_distance;

	output->throttle = 0.0f;
	output->steer = 0.0f;
	output->reverse_for = 0.0f;
	if (!input)
		return;
	error = input->heading_error < 0.0f ? -input->heading_error : input->heading_error;
	scale = input->speed_scale >= 1.0f ? input->speed_scale : 1.0f;
	speed = input->speed / scale;
	waypoint_distance = input->waypoint_distance / scale;
	/* (backing out: straight back, the heading kept, then on again) */
	if (input->reversing > 0.0f)
	{
		output->throttle = -1.0f;
		output->steer = -input->heading_error;
		return;
	}
	/* (stopped against something with the throttle open: back off a moment) */
	if (input->stalled >= 1.5f)
	{
		output->throttle = -1.0f;
		output->steer = -input->heading_error;
		output->reverse_for = 1.5f;
		return;
	}
	if (input->planned)
	{
		float wanted = AE_BOTS_DRIVE_TOP * ae_bots_drive_wanted_share(input->heading_error, waypoint_distance, input->next_turn,
			input->goal_distance > 0.0f ? input->goal_distance / scale : 0.0f);
		float top = input->top_speed > 0.0f ? input->top_speed / scale : AE_BOTS_DRIVE_TOP;
		float share = wanted / top;

		if (speed > wanted + AE_BOTS_DRIVE_BRAKE_OVER)
			output->throttle = AE_BOTS_DRIVE_BRAKE;
		else if (speed > wanted + AE_BOTS_DRIVE_COAST_OVER)
			output->throttle = 0.0f;
		else
			output->throttle = share > 1.0f ? 1.0f : share > AE_BOTS_DRIVE_THROTTLE_LEAST ? share : AE_BOTS_DRIVE_THROTTLE_LEAST;
		if (input->blocked && output->throttle > AE_BOTS_DRIVE_CRAWL)
			output->throttle = AE_BOTS_DRIVE_CRAWL;
		return;
	}
	/* (a turn: a little slower the more it must turn; a Warthog turns only while it rolls) */
	output->throttle = error < 0.5f ? 1.0f : error < 1.2f ? 0.8f : 0.6f;
	if (waypoint_distance < 5.0f && (input->next_turn > 1.0f || input->next_turn < -1.0f))
	{
		if (speed > 8.0f)
			output->throttle = -0.3f;
		else if (speed > 5.0f && output->throttle > 0.2f)
			output->throttle = 0.2f;
	}
}

int ae_bots_vehicle_map_is_open(char const *map_name)
{
	static char const *const open_maps[] = { "bloodgulch" };
	size_t index;

	if (!map_name)
		return 0;
	for (index = 0; index < sizeof(open_maps) / sizeof(open_maps[0]); index++)
	{
		if (strstr(map_name, open_maps[index]))
			return 1;
	}
	return 0;
}

int ae_bots_vehicle_may_drive(long setting, char const *map_name, int has_routes)
{
	(void)has_routes;
	return setting >= 2 || (setting == 1 && ae_bots_vehicle_map_is_open(map_name));
}

int ae_bots_vehicle_called_in_turn(int nearer_free_bots, int open_seats)
{
	return nearer_free_bots < open_seats;
}

int ae_bots_obstacle_keep(int has_collision_model)
{
	return has_collision_model != 0;
}

int ae_bots_obstacle_name_is_passable(char const *tag_name)
{
	return tag_name && (name_has(tag_name, "door") || name_has(tag_name, "gate"));
}

float ae_bots_obstacle_radius(float bounding_radius)
{
	if (bounding_radius < AE_BOTS_OBSTACLE_MIN_RADIUS)
		return AE_BOTS_OBSTACLE_MIN_RADIUS;
	return bounding_radius > AE_BOTS_OBSTACLE_MAX_RADIUS ? AE_BOTS_OBSTACLE_MAX_RADIUS : bounding_radius;
}

/* the squared distance of c from the segment a-b; *t_out the closest point's share along it (clamped 0..1) */
static float segment_distance_squared(float ax, float ay, float bx, float by, float cx, float cy, float *t_out)
{
	float dx = bx - ax, dy = by - ay, length_squared = dx * dx + dy * dy, t = 0.0f, ex, ey;

	if (length_squared > 1e-12f)
	{
		t = ((cx - ax) * dx + (cy - ay) * dy) / length_squared;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	}
	ex = ax + dx * t - cx;
	ey = ay + dy * t - cy;
	if (t_out)
		*t_out = t;
	return ex * ex + ey * ey;
}

int ae_bots_obstacle_segment_hits(float ax, float ay, float bx, float by, float cx, float cy, float clearance)
{
	return segment_distance_squared(ax, ay, bx, by, cx, cy, NULL) < clearance * clearance;
}

int ae_bots_obstacle_piece_blocked(float ax, float ay, float bx, float by, float cx, float cy, float radius, float half_width,
	float margin)
{
	return ae_bots_obstacle_segment_hits(ax, ay, bx, by, cx, cy, radius + half_width + margin);
}

int ae_bots_obstacle_aim_shift(float px, float py, float wx, float wy, float cx, float cy, float contact, float clearance,
	int hold_side, float *aim_x, float *aim_y, int *side)
{
	float dx = wx - px, dy = wy - py, length = __builtin_sqrtf(dx * dx + dy * dy), t, cross;
	float along, to_centre_squared = (cx - px) * (cx - px) + (cy - py) * (cy - py);

	if (length < 1e-4f)
		return 0;
	along = ((cx - px) * dx + (cy - py) * dy) / length;
	/* (touching it already, or the waypoint on it: nothing to go round) */
	if (to_centre_squared < contact * contact || (wx - cx) * (wx - cx) + (wy - cy) * (wy - cy) < contact * contact)
		return 0;
	/* (behind the driver, past the waypoint (the waypoint is reached first, outside contact), or the line clear of the
	ring: nothing to steer round) */
	if (along <= 0.0f || along >= length || segment_distance_squared(px, py, wx, wy, cx, cy, &t) >= clearance * clearance)
		return 0;
	cross = dx * (cy - py) - dy * (cx - px);
	/* (the centre to the left: pass on the right; dead on the line: the left) */
	*side = hold_side != 0 ? (hold_side > 0 ? 1 : -1) : cross > 0.0f ? -1 : 1;
	*aim_x = cx + (float)*side * (-dy / length) * clearance;
	*aim_y = cy + (float)*side * (dx / length) * clearance;
	return 1;
}

int ae_bots_obstacle_height_counts(float z, float zlo, float zhi)
{
	return zhi >= z - AE_BOTS_OBSTACLE_BODY_BELOW && zlo <= z + AE_BOTS_OBSTACLE_BODY_ABOVE;
}

int ae_bots_footprint_fit(float const *x, float const *y, int count, float *centre_x, float *centre_y, float *radius)
{
	float sum_x = 0.0f, sum_y = 0.0f, farthest = 0.0f;
	int index;

	if (count <= 0)
		return 0;
	for (index = 0; index < count; index++)
	{
		sum_x += x[index];
		sum_y += y[index];
	}
	*centre_x = sum_x / (float)count;
	*centre_y = sum_y / (float)count;
	for (index = 0; index < count; index++)
	{
		float dx = x[index] - *centre_x, dy = y[index] - *centre_y, squared = dx * dx + dy * dy;

		if (squared > farthest)
			farthest = squared;
	}
	*radius = ae_bots_obstacle_radius(__builtin_sqrtf(farthest));
	return 1;
}

int ae_bots_drive_spot_add(struct ae_bots_drive_spot *spots, int *count, float x, float y, float z, int kind,
	char const *hit)
{
	int index;

	for (index = 0; index < *count; index++)
	{
		float ax = spots[index].x - x, ay = spots[index].y - y, az = spots[index].z - z;

		if (ax < 0.0f) ax = -ax;
		if (ay < 0.0f) ay = -ay;
		if (az < 0.0f) az = -az;
		if (ax <= AE_BOTS_DRIVE_SPOT_CELL * 0.5f && ay <= AE_BOTS_DRIVE_SPOT_CELL * 0.5f && az <= AE_BOTS_DRIVE_SPOT_HEIGHT)
			break;
	}
	if (index == *count)
	{
		if (*count >= AE_BOTS_DRIVE_SPOTS)
			return -1;
		spots[index].x = x;
		spots[index].y = y;
		spots[index].z = z;
		spots[index].crashes = spots[index].wedges = spots[index].stucks = 0;
		spots[index].hit[0] = 0;
		(*count)++;
	}
	if (kind == AE_BOTS_DRIVE_CRASH)
		spots[index].crashes++;
	else if (kind == AE_BOTS_DRIVE_WEDGE)
		spots[index].wedges++;
	else
		spots[index].stucks++;
	if (hit && hit[0])
	{
		int at;

		for (at = 0; hit[at] && at < AE_BOTS_DRIVE_SPOT_HIT - 1; at++)
			spots[index].hit[at] = hit[at];
		spots[index].hit[at] = 0;
	}
	return index;
}

int ae_bots_drive_spots_worst(struct ae_bots_drive_spot const *spots, int count, int *order, int n)
{
	int filled = 0, index;

	for (index = 0; index < count; index++)
	{
		int total = spots[index].crashes + spots[index].wedges + spots[index].stucks, at;

		if (total <= 0)
			continue;
		/* (insertion: a later spot goes after an earlier one of the same total) */
		for (at = filled; at > 0; at--)
		{
			struct ae_bots_drive_spot const *other = &spots[order[at - 1]];

			if (other->crashes + other->wedges + other->stucks >= total)
				break;
			if (at < n)
				order[at] = order[at - 1];
		}
		if (at < n)
		{
			order[at] = index;
			if (filled < n)
				filled++;
		}
	}
	return filled;
}

void ae_bots_vehicle_dud_add(struct ae_bots_vehicle_duds *duds, long vehicle, float now)
{
	int index, pick = -1;

	if (!duds)
		return;
	for (index = 0; index < AE_BOTS_DUDS_MOST; index++)
	{
		if (duds->until[index] > 0.0f && duds->vehicle[index] == vehicle)
		{
			pick = index;
			break;
		}
	}
	for (index = 0; pick < 0 && index < AE_BOTS_DUDS_MOST; index++)
	{
		if (!(duds->until[index] > now))
			pick = index;
	}
	if (pick < 0)
	{
		pick = 0;
		for (index = 1; index < AE_BOTS_DUDS_MOST; index++)
		{
			if (duds->until[index] < duds->until[pick])
				pick = index;
		}
	}
	duds->vehicle[pick] = vehicle;
	duds->until[pick] = now + AE_BOTS_DUD_SECONDS;
}

int ae_bots_vehicle_dud_banned(struct ae_bots_vehicle_duds const *duds, long vehicle, float now)
{
	int index;

	if (!duds)
		return 0;
	for (index = 0; index < AE_BOTS_DUDS_MOST; index++)
	{
		if (duds->until[index] > 0.0f && duds->vehicle[index] == vehicle && now < duds->until[index])
			return 1;
	}
	return 0;
}

int ae_bots_vehicle_gunner_fetch(int alone_at_wheel, int gun_open, int fighting, int carrying, float mate_distance,
	long held_ticks, long rest_left_ticks)
{
	return alone_at_wheel && gun_open && !fighting && !carrying && mate_distance >= 0.0f &&
		mate_distance <= AE_BOTS_GUNNER_FETCH_REACH && held_ticks < AE_BOTS_GUNNER_FETCH_TICKS && rest_left_ticks <= 0;
}
