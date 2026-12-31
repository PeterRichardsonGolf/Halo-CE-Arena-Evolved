/*
AE_HINT_RULES.H

SQUAD HINTS (game.companions_hints): where a campaign level wants the player next, read from what its scripts wait for. The rules
alone: no engine, unit tested (port/linux/tests/ae_hint_rules_test.c). ae_hint.c reads the level and asks them.
*/

#ifndef __AE_HINT_RULES_H
#define __AE_HINT_RULES_H

/* what an expression of a level's script is, as far as a hint needs */
enum
{
	AE_HINT_OP_OTHER = 0,     /* any other call: its arguments say nothing about where to go */
	AE_HINT_OP_ANY_OF,        /* and, or, begin, a static script's body: each argument looked at alone */
	AE_HINT_OP_NOT,
	AE_HINT_OP_EQUAL,
	AE_HINT_OP_NOT_EQUAL,
	AE_HINT_OP_GREATER,
	AE_HINT_OP_LESS,
	AE_HINT_OP_VOLUME_ANY,    /* one of the objects is in the volume */
	AE_HINT_OP_VOLUME_ALL,    /* all of them are */
	AE_HINT_OP_PLAYERS,       /* (players), (player0) */
	AE_HINT_OP_FIRST_OF,      /* list_get, unit: what its first argument is */
	AE_HINT_OP_DEVICE_VALUE,  /* a device's position */
	AE_HINT_OP_GROUP_VALUE,   /* a device group's value */
	AE_HINT_OP_NUMBER,        /* constants: value, or index */
	AE_HINT_OP_VOLUME,
	AE_HINT_OP_DEVICE,
	AE_HINT_OP_GROUP,
	AE_HINT_OP_GUIDE          /* the level's own counter of its guide points: a wait on it is the guide's, not the mission's */
};

struct ae_hint_node
{
	int op;
	long first;     /* its first argument, -1 none */
	long next;      /* the argument after it, -1 none */
	long index;
	float value;
};

/* reads one expression; 0 when there is none there (a damaged map) */
typedef int (*ae_hint_read)(void *context, long expression, struct ae_hint_node *node);

enum { AE_HINT_TARGET_VOLUME = 0, AE_HINT_TARGET_DEVICE, AE_HINT_TARGET_GROUP };

struct ae_hint_target
{
	int kind;
	long index;
	int negated;    /* the script waits for the player to leave, or for the device to go back */
	int all;        /* the script waits for every object, often a retreat */
};

/* at most this many expressions are read for one condition, and this deep */
#define AE_HINT_NODES_MOST 256
#define AE_HINT_DEPTH_MOST 24

/* the places a condition waits for the player at; how many. A condition on the level's guide points gives none */
int ae_hint_scan(ae_hint_read read, void *context, long condition, struct ae_hint_target *targets, int most);

/* where a goal comes from, the best first */
enum { AE_HINT_SOURCE_GUIDE = 0 /* the guide point the level has on */,
	AE_HINT_SOURCE_FILE /* the next one by the player's MCC level file */, AE_HINT_SOURCE_NAV, AE_HINT_SOURCE_SWITCH, AE_HINT_SOURCE_PLACE,
	AE_HINT_SOURCE_EXIT /* the way to the level's next section */, AE_HINT_SOURCES };

/* why a candidate is not a goal */
enum { AE_HINT_KEPT = 0, AE_HINT_DROP_LEAVE, AE_HINT_DROP_INSIDE, AE_HINT_DROP_NO_FLOOR, AE_HINT_DROP_NO_WALK, AE_HINT_DROP_VISITED,
	AE_HINT_DROPS };

struct ae_hint_candidate
{
	int source;
	int negated;
	int inside;     /* the player is there already */
	int floor;      /* a floor to stand on was found */
	int visited;    /* the player has been there on this level */
	float walk;     /* the walk from the player, negative none */
	long age;       /* how long its script has waited, ticks */
};

int ae_hint_drop(struct ae_hint_candidate const *candidate);
char const *ae_hint_drop_name(int drop);
char const *ae_hint_source_name(int source);
/* the goal among the candidates (the best source, then the shortest walk); -1 none. without: sources left out, by bit */
int ae_hint_choose(struct ae_hint_candidate const *candidates, int count, unsigned int without);

/* whether a goal is on the right way to a known point: one is about on the walk to the other. The walks: player to goal, player to
point, goal to point; any negative: not known, 0 */
int ae_hint_right_way(float to_goal, float to_point, float between);

/* ---------- THE LEAD: the stuck clock, and what a squad member's lead does with it (ticks at 30 a second) */

#define AE_HINT_STUCK_TICKS (120 * 30)  /* no progress this long: stuck */
#define AE_HINT_LEAD_TICKS (90 * 30)    /* a lead at most this long without progress */
#define AE_HINT_COOL_TICKS (120 * 30)   /* after a lead, or with no goal */
#define AE_HINT_RESUME_TICKS (10 * 30)  /* a lead a fight ended goes on after this long without one */
#define AE_HINT_RECALL_TICKS (15 * 30)  /* a call back at most this often */
#define AE_HINT_BEHIND 10.0f            /* the player this far back: the leader waits */
#define AE_HINT_CAUGHT_UP 6.0f          /* this near again: it goes on */
#define AE_HINT_ARRIVED 4.0f            /* the player this near the goal: there */
#define AE_HINT_LOOK_EVERY (6 * 30)     /* a leader stops to look back this often, for a second */
#define AE_HINT_STALL_TICKS (8 * 30)    /* walking and no nearer this long: the way is shut */

enum { AE_HINT_IDLE = 0, AE_HINT_LEADING, AE_HINT_WAITING, AE_HINT_COOLDOWN };

/* why a lead ended */
enum { AE_HINT_END_NONE = 0, AE_HINT_END_ARRIVED, AE_HINT_END_CHECKPOINT, AE_HINT_END_REVERT, AE_HINT_END_VOLUME,
	AE_HINT_END_BSP, AE_HINT_END_NAV, AE_HINT_END_KILL, AE_HINT_END_DAMAGE, AE_HINT_END_CUTSCENE, AE_HINT_END_ORDER,
	AE_HINT_END_COMBAT, AE_HINT_END_LEADER_LOST, AE_HINT_END_NO_PATH, AE_HINT_END_NO_GOAL, AE_HINT_END_TIME,
	AE_HINT_END_FORCED, AE_HINT_ENDS };

/* what happened since the clock was last run */
struct ae_hint_events
{
	/* progress */
	int checkpoint, reverted, volume, bsp, nav, kill, damage, cutscene;
	int order;       /* the player gave the squad an order, or one stands */
	int combat;
	int nobody;      /* no one to lead or be led: the player down or a passenger, no member on foot */
	int arrived, leader_lost, behind;
};

struct ae_hint_state
{
	int phase;
	long progress;   /* the last progress, tick */
	long started;    /* the lead's start */
	long active;     /* the lead's last progress: its time runs from here */
	int resume;      /* a fight ended the lead: another starts soon after it */
	long called;     /* the last call */
	long cooled;     /* the cool-down's end */
	/* what the last run asks for: a lead to start, a call back to make, why a lead ended */
	int start, call, ended;
};

/* a level's start: the clock at zero */
void ae_hint_clock_reset(struct ae_hint_state *state, long now);
void ae_hint_clock(struct ae_hint_state *state, struct ae_hint_events const *events, long now);
/* a lead has a goal and a leader; a lead ended from outside (no goal, no path, DEV MODE's) */
void ae_hint_clock_began(struct ae_hint_state *state, long now);
void ae_hint_clock_end(struct ae_hint_state *state, int reason, long now);
char const *ae_hint_end_name(int reason);
/* the player behind the leader: farther from the goal than it, and far from it */
int ae_hint_behind(float gap, float player_to_goal, float leader_to_goal, int waiting);
/* the leader stands a second to look back */
int ae_hint_looking_back(long started, long now, float gap);
/* walking and no nearer the stage's end; best and since: the nearest yet and when (best negative: a new stage) */
int ae_hint_stalled(float *best, long *since, float distance, long now);
/* the voice for a member, of those the level has (by bit); -1 with fewer than two: the call sound */
int ae_hint_voice(unsigned int have, long member);

#endif
