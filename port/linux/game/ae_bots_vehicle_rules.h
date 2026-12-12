/*
AE_BOTS_VEHICLE_RULES.H

The bots' vehicles (ae_bots_vehicle.c, notes/specs/2026-10-16-bots-infinite.md
area 4): which seat a bot on foot goes for, when a bot in a seat gets out, and
(the driving spike) the throttle and steering of a bot at the wheel. Pure
numbers only (no engine types), unit-tested in
port/linux/tests/ae_bots_vehicle_rules_test.c.

Seats, as a player takes them (the action button at the seat's entrance):
- GUNNER: a free gunner seat (a Warthog's chain gun, a gun turret) of a vehicle
  near the bot (bots notice vehicles within 10 units) and a few
  units off its way (or anywhere within 10 while it is losing a fight), or of a
  vehicle a teammate drives (within 15); never while it is
  winning a fight (it fights on), never for a bot that holds a place (a CTF
  defender, the hill's holder) or holds the objective in its hands (a trigger
  pull drops the flag or the ball, players.c: a carrier never pulls one).
- PASSENGER: the free passenger seat of a vehicle a teammate drives (within 15); a carrier
  may take it (it rides home without a trigger).
- DRIVER (the spike, debug.bot_vehicles 2): an empty Warthog or Ghost within 18
  when its goal is far (25), the detour to it at most half the way. A Scorpion has a valuation of its own: an
  objective trip of 60 or more over open ground (AE_BOTS_TANK_DRIVE_GOAL), a detour of 0.3 of the way at most; a roaming bot
  (Slayer) out of a fight takes one standing on open ground; never a fighting bot's; at a lower score than a light vehicle.
- Never a seat in a hull nearly gone (ae_bots_vehicle_hull_low).
- Never a vehicle moving faster than 2 units a second (the limit), a
  flipped or wrecked one, one an enemy is in, a seat another bot goes for, nor
  the one it just left. No Banshee (no flying). A Scorpion's driver has its cannon and chain gun; its other seats only ride.

Leaving (the action button again), after 1.5 seconds in the seat at least
(wrecked or flipped at once): wrecked; flipped; a gunner without a driver for
8 seconds and no fight for 3; a passenger without a driver for 2; any rider
of a vehicle standing still (under the 'active' speed) for 15 seconds,
a passenger for 4, a gun turret's 8 seconds after its last fight; near its goal (8 units); going away from a goal still far
(15 units) for 3 seconds; a bot that comes to hold a place.
*/

#ifndef __AE_BOTS_VEHICLE_RULES_H
#define __AE_BOTS_VEHICLE_RULES_H

/* a vehicle's kind, by its tag's name */
enum ae_bots_vehicle_class
{
	AE_BOTS_VEHICLE_OTHER = 0,
	AE_BOTS_VEHICLE_WARTHOG,
	AE_BOTS_VEHICLE_ROCKET_WARTHOG,
	AE_BOTS_VEHICLE_GHOST,
	AE_BOTS_VEHICLE_SCORPION,
	AE_BOTS_VEHICLE_BANSHEE,
	AE_BOTS_VEHICLE_TURRET,
	AE_BOTS_VEHICLE_CLASSES
};

/* a seat's role */
enum ae_bots_seat_kind
{
	AE_BOTS_SEAT_NONE = 0,
	AE_BOTS_SEAT_DRIVER,
	AE_BOTS_SEAT_GUNNER,
	AE_BOTS_SEAT_PASSENGER,
	AE_BOTS_SEAT_KINDS
};

/* who drives a vehicle */
enum ae_bots_vehicle_driver
{
	AE_BOTS_DRIVER_NONE = 0,
	AE_BOTS_DRIVER_TEAMMATE,
	AE_BOTS_DRIVER_ENEMY
};

/* why a rider gets out (0: it stays) */
enum ae_bots_vehicle_leave
{
	AE_BOTS_LEAVE_STAY = 0,
	AE_BOTS_LEAVE_WRECKED,
	AE_BOTS_LEAVE_FLIPPED,
	AE_BOTS_LEAVE_NO_DRIVER,
	AE_BOTS_LEAVE_PARKED,
	AE_BOTS_LEAVE_THERE,
	AE_BOTS_LEAVE_AWAY,
	AE_BOTS_LEAVE_HOLD,
	AE_BOTS_LEAVE_STUCK,
	/* a rider (no gun of its own) with an enemy close on foot; the vehicle about to die */
	AE_BOTS_LEAVE_FOE,
	AE_BOTS_LEAVE_DYING,
	AE_BOTS_LEAVE_REASONS
};

/* (vehicle tuning) vehicles noticed within this many units; entered when moving
under this speed (units a second); 'active' (not parked) above this speed */
#define AE_BOTS_VEHICLE_NOTICE 10.0f
/* (CE's maps park their vehicles off the paths out of a base: box games) a vehicle a teammate drives is noticed
further; the driving spike's driver goes further for an empty Warthog when its goal is far */
#define AE_BOTS_VEHICLE_NOTICE_DRIVEN 15.0f
#define AE_BOTS_VEHICLE_NOTICE_DRIVE 18.0f
#define AE_BOTS_VEHICLE_ENTER_SPEED 2.0f
#define AE_BOTS_VEHICLE_ACTIVE_SPEED 1.3f
/* a gunner seat of a vehicle no one drives: this far off the bot's way at most (or this near without a goal) */
#define AE_BOTS_VEHICLE_OFF_ROUTE 4.0f
#define AE_BOTS_VEHICLE_NEAR_NO_GOAL 6.0f
/* (the driving spike) a goal this far makes a bot drive; the detour to the vehicle at most this part of the way
(and 8 units at least) */
#define AE_BOTS_VEHICLE_DRIVE_GOAL 25.0f
#define AE_BOTS_VEHICLE_DRIVE_DETOUR 0.5f
/* a gunner with no driver this many seconds, hurt with its shield mostly gone, gets out (owner's 0.7.3 list: "leave
driverless gun seats under fire") */
#define AE_BOTS_VEHICLE_EXPOSED_GUN 3.0f

/* a Scorpion is driven (by a bot of its own accord) only on a long objective trip over open ground: 60 units at least */
#define AE_BOTS_TANK_DRIVE_GOAL 60.0f
#define AE_BOTS_TANK_DRIVE_DETOUR 0.3f
#define AE_BOTS_TANK_DRIVE_SCORE 0.55f
/* a hull below this fraction takes no new rider (the leave rule's 0.2 and a margin: a carrier boarded a Warthog at 0.2 and
got out again 1.5 s later) */
#define AE_BOTS_VEHICLE_HULL_LOW 0.3f
/* a driver or gunner leaves a dying hull that has stood this many seconds */
#define AE_BOTS_VEHICLE_DYING_PARKED 2.0f
/* a teammate's round at the driver's vehicle is a hail only from a teammate on foot this near; it stops the driver this many
seconds in all (a stop), then it drives on */
#define AE_BOTS_VEHICLE_HAIL_NEAR 12.0f
#define AE_BOTS_VEHICLE_HAIL_WAIT_MAX 3.0f
int ae_bots_vehicle_hull_low(float body_vitality);
/* SPEED-AWARE DRIVING (owner 11-05: the AE ghost is 20% quicker and bots drove it at stock-ghost marks): the factor by which a
vehicle's own top speed (world units a tick, the vehicle tag's, after any AE tune) outruns the stock one the thresholds were
tuned for: the stock Ghost's 0.225; 1 for any other vehicle or a slower tag; at most 2 */
#define AE_BOTS_GHOST_STOCK_SPEED 0.225f
float ae_bots_vehicle_speed_scale(int vehicle_class, float top_speed_per_tick);
/* whether a hail still holds the driver: the hailer's distance, the driver in a fight of its own, seconds waited in this stop */
int ae_bots_vehicle_hail_holds(float hailer_distance, int fighting, float waited);

/* CREW WAIT (owner 11-14, "warthog drivers park waiting for crew"; his 11-14 Blood Gulch game: drivers who had just got in
at the blue base sat 7-8 s, the gunner wait's 4 s then the rider wait's 5 s, for teammates walking past). A teammate on
foot is coming to the vehicle when within AE_BOTS_VEHICLE_CREW_AT of it, or within AE_BOTS_VEHICLE_CREW_NEAR and heading at
it (its move within the cone, cos AE_BOTS_VEHICLE_CREW_CONE) at AE_BOTS_VEHICLE_CREW_PACE world units a tick or more toward
it; a teammate bot only when it is going for this vehicle. One stop for crew (the gunner wait and the rider wait together)
lasts at most AE_BOTS_VEHICLE_CREW_STOP_TICKS. */
#define AE_BOTS_VEHICLE_CREW_AT 2.0f
#define AE_BOTS_VEHICLE_CREW_NEAR 8.0f
#define AE_BOTS_VEHICLE_CREW_CONE 0.8f
#define AE_BOTS_VEHICLE_CREW_PACE 0.05f
#define AE_BOTS_VEHICLE_CREW_STOP_TICKS 150
/* (a driver does not leave without a gunner who is on the way) a human
teammate is coming from as far as AE_BOTS_VEHICLE_CREW_NEAR_HUMAN, heading at the vehicle as above; a stop for a gunner
(a bot going for the gunner seat, or a human coming) lasts at most AE_BOTS_VEHICLE_GUNNER_STOP_TICKS */
#define AE_BOTS_VEHICLE_CREW_NEAR_HUMAN 20.0f
#define AE_BOTS_VEHICLE_GUNNER_STOP_TICKS 300
/* whether a teammate on foot is coming: (dx, dy) from it to the vehicle, its move (vx, vy) a tick; bot: it is a bot,
going_for_it: (a bot) it is going for this vehicle */
int ae_bots_vehicle_crew_coming(float dx, float dy, float vx, float vy, int bot, int going_for_it);
/* the ticks left of a stop for crew begun at stop_tick (0: no stop yet, the whole stop left) */
long ae_bots_vehicle_crew_stop_left(long stop_tick, long now);
/* the same for a stop for a gunner (AE_BOTS_VEHICLE_GUNNER_STOP_TICKS) */
long ae_bots_vehicle_gunner_stop_left(long stop_tick, long now);

/* the vehicle's kind from its tag's name (the stock multiplayer vehicles: vehicles\warthog\mp_warthog,
vehicles\rwarthog\rwarthog, vehicles\ghost\ghost_mp, vehicles\scorpion\scorpion_mp, vehicles\banshee\banshee_mp,
vehicles\c gun turret\c gun turret_mp; community maps' copies keep those words) */
int ae_bots_vehicle_class_of_name(char const *tag_name);
/* a seat's role from its flags: the driver's, a gunner's, else a passenger's; a turret's one seat is a gunner's;
NONE for a seat of a vehicle the bots leave alone (a Banshee's) */
int ae_bots_vehicle_seat_kind(int vehicle_class, int driver_flag, int gunner_flag);
/* the object a rider's line of sight passes through: the vehicle it rides (its outermost one, given as
ultimate_parent_index; -1, or the unit itself, for a unit on foot), so that the ray starts outside it; else the unit.
(The gunner's head sits inside the Warthog's collision: in box games on Death Island, 23-46% of a RECRUIT gunner's
rays at enemies ended on its own rocket Warthog, 41% on its own Warthog, so a seated bot lost its target again and
again, and each new sighting began its reaction time again: the rocket Warthog's gunners hardly fired. Collision
skips an ignored object's riders too: the bot itself.) */
long ae_bots_vehicle_sight_ignore_of(long unit_index, long ultimate_parent_index);

/* a seat a bot on foot might go for */
struct ae_bots_seat_offer
{
	int vehicle_class;
	int seat;
	/* from the bot to the seat's entrance; the entrance's distance from the bot's way to its goal (negative: no
	goal) */
	float distance;
	float off_route;
	/* how much longer its way is by the seat (to the entrance, then on to the goal, less straight to the goal;
	negative: no goal) */
	float detour;
	/* the vehicle's speed (units a second) */
	float speed;
	int alive;
	int upright;
	int driver;
	/* an enemy rides it; another bot goes for this seat; the bot left this vehicle a moment ago */
	int enemy_aboard;
	int reserved;
	int recently_left;
	/* the hull is nearly gone (ae_bots_vehicle_hull_low): a seat in it is a seat in a wreck-to-be (0: healthy) */
	int hull_low;
	/* the bot's team gave this vehicle up as stuck lately (ae_bots_vehicle_dud_banned) */
	int dud;
	/* a Scorpion's trip: the goal's ground is open and wide enough for a tank (0: not known or cramped) */
	int open_route;
};

/* the bot on foot */
struct ae_bots_vehicle_situation
{
	/* an enemy in sight; it is winning that fight (its confidence high) */
	int fighting;
	int winning;
	/* it holds the objective in its hands (the flag, the ball) */
	int carrying;
	/* it holds a place (defends its flag, holds the hill) */
	int holds_place;
	/* the driving spike is on */
	int may_drive;
	/* how far its goal is (negative: none) */
	float goal_distance;
	/* it roams with no objective to play (Slayer, or no role): a free wheel near by is a reason of its own to drive,
	whatever its roaming place (owner 11-02, Slayer: "sometimes they drive sometimes they dont": only a far roaming
	place past a vehicle made a driver) */
	int roams;
};

/* how much the bot wants the seat, 0 (not at all) to 1; the best seat of those over 0 is the one it goes for */
float ae_bots_vehicle_seat_score(struct ae_bots_vehicle_situation const *situation, struct ae_bots_seat_offer const *offer);

/* a bot in a seat */
struct ae_bots_ride
{
	int seat;
	int alive;
	int upright;
	/* seconds: in the seat; without a driver (0 with one); the vehicle under the active speed; since its last
	fight; going away from its goal */
	float seated;
	float without_driver;
	float parked;
	float since_fight;
	float going_away;
	/* how far its goal is (negative: none: Slayer's gunner fights wherever it is driven) */
	float goal_distance;
	int holds_place;
	/* a gun turret: it never moves; its gunner stays while it fights, and gets out 8 seconds after its last fight */
	int stationary;
	/* the UT spike's gunner patience (HALO_BOTS_UT, on by default): 0 keeps the gunner's times before it */
	int patient_gunner;
	/* hurt in the last moment with its shield mostly gone: a gun with no one at the wheel is a sitting target */
	int under_fire;
	/* a tank's rider seat: it hops off sooner and from further from its goal */
	int tank;
	/* an enemy on foot within a rider's reach to fight it; the vehicle's hull nearly gone */
	int foe_near;
	int dying;
	/* a driver with a person (not a bot) in another seat: it keeps driving them, never out for being there, parked or
	away from its goal (owner 11-08: a called driver with him on the gun drove, got out at its goal, got in again, over
	and over); out only as anyone would be (wrecked, flipped, dying, stuck) */
	int person_aboard;
};

/* whether the rider gets out now, and why (AE_BOTS_LEAVE_STAY: it stays) */
int ae_bots_vehicle_leave(struct ae_bots_ride const *ride);
/* the reason's name for halo.log */
char const *ae_bots_vehicle_leave_name(int reason);
char const *ae_bots_vehicle_seat_name(int seat);
char const *ae_bots_vehicle_class_name(int vehicle_class);

/* ---------- the driving spike */

struct ae_bots_drive_input
{
	/* radians from the vehicle's heading to its next waypoint (-pi..pi); how far that waypoint is; the turn at it
	to the one after (radians, 0 straight on) */
	float heading_error;
	float waypoint_distance;
	float next_turn;
	/* the vehicle's speed forward (units a second; negative backwards) */
	float speed;
	/* seconds it has not moved while the throttle was open; seconds of reversing left (0 none) */
	float stalled;
	float reversing;
	/* ae_bots_vehicle_speed_scale (0: 1): the speed and the waypoint's distance are read in stock-vehicle terms, so the corner and
	arrival slow-downs start sooner by the factor */
	float speed_scale;
	/* PLANNED DRIVING (0.9.0, debug.bots_drive_classic off): the speed is planned ahead (AE_BOTS_DRIVE_* below), not only
	eased in the last units before a sharp turn. The goal's distance (0: none, as in a fight: no slowing for it) */
	int planned;
	float goal_distance;
	/* (planned) the vehicle's own top speed (units a second, its tag's; 0: AE_BOTS_DRIVE_TOP): the planned speeds are speeds
	safe for any vehicle, and the throttle is the share of this vehicle's top speed that makes them (a Scorpion, 4.2, needs
	more throttle for a corner's speed than a Warthog, 7.7); the way ahead blocked on both sides too (AE_BOTS_DRIVE_CRAWL) */
	float top_speed;
	int blocked;
};

struct ae_bots_drive_output
{
	/* -1 (full reverse) to 1 (full ahead) */
	float throttle;
	/* the heading to steer for, from the waypoint's (radians): 0 straight at it */
	float steer;
	/* start reversing for this many seconds (0: no) */
	float reverse_for;
};

/* PLANNED DRIVING (owner 2026-11-11, after play-testing: "we have tried to fix it many times and it still isn't quite
there"; Snow Grove's drivers wedged 9 times and were stuck 13 s a minute). The speed a driver wants is planned, then the
throttle chases it; braking or coasting when too fast. In stock-vehicle terms (speeds and distances over speed_scale):
- the aim: how far the waypoint is off the nose: under AIM_STRAIGHT the full speed, under AIM_WIDE a share AIM_TURN of it,
  past that AIM_SHARP (a Warthog turns only while it rolls: never 0);
- a corner: within CORNER_REACH of a waypoint whose turn is past CORNER_LEAST_TURN, the slowest share at the corner grows
  with the turn's sharpness (a = turn / pi: (1 - a)^2 (1 - CORNER_SLOWEST) + CORNER_SLOWEST) and the speed falls with the
  square of the distance to it, from the full speed at CORNER_REACH: sharper and nearer, slower;
- the goal: within GOAL_REACH of it, from the full speed down to GOAL_SLOWEST at it;
- the throttle: under the wanted speed, open by the wanted share (at least THROTTLE_LEAST); over it by more than
  COAST_OVER, off; by more than BRAKE_OVER, BRAKE. Backing off (reversing, stalled) as the classic rules. */
#define AE_BOTS_DRIVE_TOP 9.0f
#define AE_BOTS_DRIVE_AIM_STRAIGHT 0.5f
#define AE_BOTS_DRIVE_AIM_WIDE 1.5f
#define AE_BOTS_DRIVE_AIM_TURN 0.45f
#define AE_BOTS_DRIVE_AIM_SHARP 0.3f
#define AE_BOTS_DRIVE_CORNER_REACH 12.0f
#define AE_BOTS_DRIVE_CORNER_LEAST_TURN 0.3f
#define AE_BOTS_DRIVE_CORNER_SLOWEST 0.25f
#define AE_BOTS_DRIVE_GOAL_REACH 10.0f
#define AE_BOTS_DRIVE_GOAL_SLOWEST 0.3f
#define AE_BOTS_DRIVE_THROTTLE_LEAST 0.25f
#define AE_BOTS_DRIVE_COAST_OVER 1.0f
#define AE_BOTS_DRIVE_BRAKE_OVER 3.0f
#define AE_BOTS_DRIVE_BRAKE -0.3f
/* the planned driving, after play-testing (owner 2026-11-11, the rest of the driving list):
- AIM PAST THE CORNER: within CUT_REACH of its waypoint, a turn there under CUT_SHARP (radians, 115 degrees) is cut: the
  driver aims at the point after it, so it starts the turn before it reaches the corner instead of overshooting it;
- CRAWL: the way ahead blocked and neither side clear, the throttle is at most CRAWL (no ramming), until it stalls and
  backs off;
- A NEW GOAL: the NEW_GOAL_RUN-th wedge in a run (each within the run's 20 s of the last) gives up the goal, not only the
  route: backing off and driving into the same trap again is no way out (AE_BOTS_VEHICLE_REVERSES still gets it out after
  more). */
#define AE_BOTS_DRIVE_CUT_REACH 6.0f
#define AE_BOTS_DRIVE_CUT_SHARP 2.0f
#define AE_BOTS_DRIVE_CRAWL 0.1f
#define AE_BOTS_DRIVE_NEW_GOAL_RUN 2
/* whether a planned driver aims past its waypoint, this far (stock-vehicle terms), at the point after it, the turn there
this sharp (radians) */
int ae_bots_drive_cut_corner(float waypoint_distance, float next_turn);
/* whether this wedge (its number in the run, 1 the first) gives up the goal */
int ae_bots_drive_new_goal(int wedge_run);
/* the share of the top speed a planned driver wants (0..1), its inputs in stock-vehicle terms */
float ae_bots_drive_wanted_share(float heading_error, float waypoint_distance, float next_turn, float goal_distance);

/* the drive counters (debug.bot_events' "bots: ev=drive_stats" minute line), the same for both driving modes: a bump is the
forward speed falling by more than BUMP_FALL in one tick from over BUMP_FROM, not braking (a coast counts: the planned driving
coasts); stuck, under STUCK_SPEED with the throttle pressed STUCK_THROTTLE or more either way (a crawl counts, a coast does not;
reversing counts) (units a second) */
#define AE_BOTS_DRIVE_BUMP_FROM 3.0f
#define AE_BOTS_DRIVE_BUMP_FALL 0.4f
#define AE_BOTS_DRIVE_STUCK_SPEED 0.5f
#define AE_BOTS_DRIVE_STUCK_THROTTLE 0.1f
int ae_bots_drive_bump(float previous_speed, float speed, float throttle);
int ae_bots_drive_stuck(float speed, float throttle);

/* the controls for the next tick */
void ae_bots_vehicle_drive(struct ae_bots_drive_input const *input, struct ae_bots_drive_output *output);

/* a Scorpion's driver in a fight, in world units. Its hull turns to the aim only while it moves, so it stands to shoot
at what is off to its side. The shell's blast reaches 3.25: not fired nearer than AE_BOTS_TANK_SHELL_LEAST */
#define AE_BOTS_TANK_SHELL_LEAST 5.0f
#define AE_BOTS_TANK_SHELL_MOST 70.0f
#define AE_BOTS_TANK_CHAIN_MOST 25.0f
#define AE_BOTS_TANK_BACK_OFF 4.0f
#define AE_BOTS_TANK_HOLD 20.0f
#define AE_BOTS_TANK_CREEP 0.5f
#define AE_BOTS_TANK_CREEP_OFF_HULL 1.0f
/* the ticks between presses of the cannon's trigger: a press a shot, the weapon's own reload deciding when it fires */
#define AE_BOTS_TANK_SHELL_PRESS_TICKS 10
/* which guns reach this far */
void ae_bots_tank_guns(float distance, int *cannon, int *chain_gun);
/* the throttle in a fight, the target this far and this far off the hull's heading (radians) */
float ae_bots_tank_fight_throttle(float distance, float off_hull);

/* debug.bot_vehicles 1 lets bots drive on the open maps only (Blood Gulch: on the others drivers still wedge, circle on
hills and flip, nav file or not), until the other maps are tuned; a map's name holds one of the open names (a port's
"bloodgulch_ce" too). 2: everywhere (the driving test lists); 0: never. has_routes is not used at 1. */
int ae_bots_vehicle_map_is_open(char const *map_name);
/* LOADING UP (fast): a bot answers a honk when fewer free teammates stand nearer than there are open
seats, so the nearest fill the vehicle; a walk across the map is no answer */
int ae_bots_vehicle_called_in_turn(int nearer_free_bots, int open_seats);
int ae_bots_vehicle_may_drive(long setting, char const *map_name, int has_routes);

/* SCENERY OBSTACLES (0.9.2, owner 2026-11-14, Blood Gulch: drivers rammed boulders, trees and bushes; the path graph is the
collision BSP, which holds no scenery). Each placed scenery object (not a machine: doors and gates must stay passable) that has a collision model is a circle on the
ground (its bounding sphere's centre and radius, kept between MIN and MAX); a model-less object is skipped, whatever its
size (a bush has collision a vehicle hits). A driver's route pays for edges within radius + its half-width + MARGIN of one,
and its aim point is shifted round one its line to the waypoint would cut within the same clearance. bots.drive_obstacles
(on) switches both off. */
#define AE_BOTS_OBSTACLE_MIN_RADIUS 0.3f
#define AE_BOTS_OBSTACLE_MAX_RADIUS 8.0f
#define AE_BOTS_OBSTACLE_MARGIN 1.0f
/* the second ray set's height above the vehicle's origin (the first leaves at 0.6), and how far ahead an obstacle steers the aim */
#define AE_BOTS_OBSTACLE_LOW_RAY 0.25f
#define AE_BOTS_OBSTACLE_DODGE_REACH 30.0f
/* the table's size per map: the first objects in the order they were placed; the rest are dropped (counted in
ev=drive_obstacles) */
#define AE_BOTS_OBSTACLE_MAXIMUM 1024
/* whether an object is kept (it has a collision model a vehicle can hit), and its circle's radius */
int ae_bots_obstacle_keep(int has_collision_model);
/* whether a tag name is a door or a gate (letters' case aside): scenery a vehicle is meant to pass, never an obstacle */
int ae_bots_obstacle_name_is_passable(char const *tag_name);
float ae_bots_obstacle_radius(float bounding_radius);
/* whether the segment a-b passes closer than clearance to the centre c (the same as touching: a tangent is clear) */
int ae_bots_obstacle_segment_hits(float ax, float ay, float bx, float by, float cx, float cy, float clearance);
/* whether a path piece (the edge a-b) is blocked by an obstacle: within radius + half_width + margin of it */
int ae_bots_obstacle_piece_blocked(float ax, float ay, float bx, float by, float cx, float cy, float radius, float half_width,
	float margin);
/* the aim shift: from p to the waypoint w, the line passing the obstacle (c) closer than clearance (radius + half-width +
margin) with the obstacle ahead of p: TRUE with the new aim point (a clearance from c, square to the line, on the side away
from c, which is the side with more room) and side (+1 left of the line's heading, -1 right); FALSE with nothing changed
when clear. It steers inside the clearance ring too, the driver or the waypoint within it: only contact (radius +
half-width: the vehicle touches it, or the waypoint is on it) ends it, the backing off's to handle; an obstacle past the
waypoint is left to the next leg. hold_side (+1, -1; 0
none) is used instead of the side away from c: a driver holds its side a while, so two close obstacles cannot flip it. */
int ae_bots_obstacle_aim_shift(float px, float py, float wx, float wy, float cx, float cy, float contact, float clearance,
	int hold_side, float *aim_x, float *aim_y, int *side);
/* whether an obstacle spanning zlo..zhi is at the height of a vehicle whose origin is at z: its body from
AE_BOTS_OBSTACLE_BODY_BELOW under it to AE_BOTS_OBSTACLE_BODY_ABOVE over it (a rock up on a ledge does not steer the lane
under it) */
#define AE_BOTS_OBSTACLE_BODY_BELOW 0.5f
#define AE_BOTS_OBSTACLE_BODY_ABOVE 2.0f
int ae_bots_obstacle_height_counts(float z, float zlo, float zhi);

/* SCENERY FOOTPRINTS: an object's circle is measured where a vehicle meets it. At the map's load rays at
AE_BOTS_FOOTPRINT_HEIGHTS over the ground under it, from AE_BOTS_FOOTPRINT_RAYS directions round it, find the points of its
collision they hit; the circle is their middle and the farthest of them from it. A tree's is its trunk, not its canopy (the
bounding sphere: a tall pine's is 7.7 across); an object none of the rays meets is above the vehicles (a canopy, a sign up a
wall) and is no obstacle. FALSE for no points. */
#define AE_BOTS_FOOTPRINT_RAYS 16
#define AE_BOTS_FOOTPRINT_HEIGHT_COUNT 3
#define AE_BOTS_FOOTPRINT_HEIGHTS { 0.4f, 1.0f, 1.6f }
int ae_bots_footprint_fit(float const *x, float const *y, int count, float *centre_x, float *centre_y, float *radius);

/* DRIVE SPOTS: the places of a game's drive troubles (crash, wedge, stuck), for the ev=drive_spots line naming the worst
few. A trouble within AE_BOTS_DRIVE_SPOT_CELL / 2 across and AE_BOTS_DRIVE_SPOT_HEIGHT up or down of a spot's first one
is that spot's; at most AE_BOTS_DRIVE_SPOTS a game (the rest are not kept). hit: what the vehicle hit there, the latest
named. */
#define AE_BOTS_DRIVE_SPOTS 64
#define AE_BOTS_DRIVE_SPOT_CELL 4.0f
#define AE_BOTS_DRIVE_SPOT_HEIGHT 3.0f
#define AE_BOTS_DRIVE_SPOT_HIT 64
enum { AE_BOTS_DRIVE_CRASH, AE_BOTS_DRIVE_WEDGE, AE_BOTS_DRIVE_STUCK };
struct ae_bots_drive_spot
{
	float x, y, z;
	int crashes, wedges, stucks;
	char hit[AE_BOTS_DRIVE_SPOT_HIT];
};
/* the trouble added: its spot's index, -1 when the list is full and it is in none */
int ae_bots_drive_spot_add(struct ae_bots_drive_spot *spots, int *count, float x, float y, float z, int kind,
	char const *hit);
/* the worst n spots (most troubles first; the earlier spot first on a tie) into order: how many */
int ae_bots_drive_spots_worst(struct ae_bots_drive_spot const *spots, int count, int *order, int n);

/* A TEAM'S DUD VEHICLES: a driver that gives its vehicle up as stuck bans it for its team for AE_BOTS_DUD_SECONDS; no bot of that
team takes a seat in it (the wheel, the gun or a ride) or answers a honk to it meanwhile (a vehicle that tipped over is already
no seat: ae_bots_seat_offer's upright) */
#define AE_BOTS_DUD_SECONDS 60.0f
#define AE_BOTS_DUDS_MOST 8
struct ae_bots_vehicle_duds
{
	long vehicle[AE_BOTS_DUDS_MOST];
	/* the second each ban ends (0: an empty entry) */
	float until[AE_BOTS_DUDS_MOST];
};
/* the vehicle banned from now: one already in the table has its ban renewed, else an entry whose ban has ended is taken, else
the one that ends first */
void ae_bots_vehicle_dud_add(struct ae_bots_vehicle_duds *duds, long vehicle, float now);
int ae_bots_vehicle_dud_banned(struct ae_bots_vehicle_duds const *duds, long vehicle, float now);

/* A DRIVER FETCHES A GUNNER: alone at the wheel with the gun seat empty, not fighting and not carrying a flag, a driver with a
free teammate on foot within AE_BOTS_GUNNER_FETCH_REACH of it (mate_distance negative: none, or one is already on its way)
stops there and honks, for at most AE_BOTS_GUNNER_FETCH_TICKS (held_ticks: how long it has stopped), then drives on and does not
stop again for AE_BOTS_GUNNER_FETCH_REST_TICKS. 1: stop */
#define AE_BOTS_GUNNER_FETCH_REACH 25.0f
#define AE_BOTS_GUNNER_FETCH_TICKS 120
#define AE_BOTS_GUNNER_FETCH_REST_TICKS 750
int ae_bots_vehicle_gunner_fetch(int alone_at_wheel, int gun_open, int fighting, int carrying, float mate_distance,
	long held_ticks, long rest_left_ticks);

#endif
