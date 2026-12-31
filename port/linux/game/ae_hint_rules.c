/*
AE_HINT_RULES.C

See ae_hint_rules.h.
*/

#include <stddef.h>
#include "ae_hint_rules.h"

struct scan
{
	ae_hint_read read;
	void *context;
	struct ae_hint_target *targets;
	int most, count, nodes, guide;
};

static int read_node(struct scan *scan, long expression, struct ae_hint_node *node)
{
	if (expression == -1 || scan->nodes >= AE_HINT_NODES_MOST)
		return 0;
	scan->nodes++;
	return scan->read(scan->context, expression, node);
}

static void add(struct scan *scan, int kind, long index, int negated, int all)
{
	int at;

	for (at = 0; at < scan->count; at++)
	{
		if (scan->targets[at].kind == kind && scan->targets[at].index == index && scan->targets[at].negated == negated)
			return;
	}
	if (scan->count >= scan->most)
		return;
	scan->targets[scan->count].kind = kind;
	scan->targets[scan->count].index = index;
	scan->targets[scan->count].negated = negated;
	scan->targets[scan->count].all = all;
	scan->count++;
}

/* whether an argument is the player */
static int is_players(struct scan *scan, long expression, int depth)
{
	struct ae_hint_node node;

	if (depth > AE_HINT_DEPTH_MOST || !read_node(scan, expression, &node))
		return 0;
	if (node.op == AE_HINT_OP_PLAYERS)
		return 1;
	return node.op == AE_HINT_OP_FIRST_OF && is_players(scan, node.first, depth + 1);
}

/* a comparison of a device's value with a number: the script waits for it to rise (a door to open, a switch to be pressed), or
to fall (negated) */
static void compare(struct scan *scan, struct ae_hint_node const *node, int negated)
{
	struct ae_hint_node sides[2], what;
	int device, rises;

	if (!read_node(scan, node->first, &sides[0]) || !read_node(scan, sides[0].next, &sides[1]))
		return;
	if (sides[0].op == AE_HINT_OP_GUIDE || sides[1].op == AE_HINT_OP_GUIDE)
	{
		scan->guide = 1;
		return;
	}
	device = sides[0].op == AE_HINT_OP_DEVICE_VALUE || sides[0].op == AE_HINT_OP_GROUP_VALUE ? 0 :
		sides[1].op == AE_HINT_OP_DEVICE_VALUE || sides[1].op == AE_HINT_OP_GROUP_VALUE ? 1 : -1;
	if (device < 0 || sides[!device].op != AE_HINT_OP_NUMBER || !read_node(scan, sides[device].first, &what) ||
		what.op != (sides[device].op == AE_HINT_OP_DEVICE_VALUE ? AE_HINT_OP_DEVICE : AE_HINT_OP_GROUP))
	{
		return;
	}
	if (node->op == AE_HINT_OP_EQUAL)
		rises = sides[!device].value > 0.0f;
	else if (node->op == AE_HINT_OP_NOT_EQUAL)
		rises = sides[!device].value <= 0.0f;
	else
		rises = (node->op == AE_HINT_OP_GREATER) == (device == 0);
	add(scan, what.op == AE_HINT_OP_DEVICE ? AE_HINT_TARGET_DEVICE : AE_HINT_TARGET_GROUP, what.index, rises ? negated : !negated, 0);
}

static void visit(struct scan *scan, long expression, int negated, int depth)
{
	struct ae_hint_node node, volume;
	long argument;

	if (depth > AE_HINT_DEPTH_MOST || !read_node(scan, expression, &node))
		return;
	switch (node.op)
	{
	case AE_HINT_OP_ANY_OF:
	case AE_HINT_OP_NOT:
		for (argument = node.first; argument != -1 && scan->nodes < AE_HINT_NODES_MOST;)
		{
			struct ae_hint_node child;

			visit(scan, argument, node.op == AE_HINT_OP_NOT ? !negated : negated, depth + 1);
			if (!read_node(scan, argument, &child))
				break;
			argument = child.next;
		}
		break;
	case AE_HINT_OP_EQUAL:
	case AE_HINT_OP_NOT_EQUAL:
	case AE_HINT_OP_GREATER:
	case AE_HINT_OP_LESS:
		compare(scan, &node, negated);
		break;
	case AE_HINT_OP_VOLUME_ANY:
	case AE_HINT_OP_VOLUME_ALL:
		if (read_node(scan, node.first, &volume) && volume.op == AE_HINT_OP_VOLUME && is_players(scan, volume.next, depth + 1))
			add(scan, AE_HINT_TARGET_VOLUME, volume.index, negated, node.op == AE_HINT_OP_VOLUME_ALL);
		break;
	case AE_HINT_OP_GUIDE:
		scan->guide = 1;
		break;
	default:
		break;
	}
}

int ae_hint_scan(ae_hint_read read, void *context, long condition, struct ae_hint_target *targets, int most)
{
	struct scan scan = { NULL, NULL, NULL, 0, 0, 0, 0 };

	scan.read = read;
	scan.context = context;
	scan.targets = targets;
	scan.most = most;
	visit(&scan, condition, 0, 0);
	return scan.guide ? 0 : scan.count;
}

int ae_hint_drop(struct ae_hint_candidate const *candidate)
{
	if (candidate->negated)
		return AE_HINT_DROP_LEAVE;
	if (candidate->inside)
		return AE_HINT_DROP_INSIDE;
	if (!candidate->floor)
		return AE_HINT_DROP_NO_FLOOR;
	if (candidate->walk < 0.0f)
		return AE_HINT_DROP_NO_WALK;
	return candidate->visited ? AE_HINT_DROP_VISITED : AE_HINT_KEPT;
}

char const *ae_hint_drop_name(int drop)
{
	static char const *const names[AE_HINT_DROPS] = { "kept", "waits for leaving", "inside already", "no floor", "no walk", "visited" };

	return drop >= 0 && drop < AE_HINT_DROPS ? names[drop] : "?";
}

char const *ae_hint_source_name(int source)
{
	static char const *const names[AE_HINT_SOURCES] = { "guide", "file", "nav", "switch", "place", "exit" };

	return source >= 0 && source < AE_HINT_SOURCES ? names[source] : "?";
}

int ae_hint_choose(struct ae_hint_candidate const *candidates, int count, unsigned int without)
{
	int at, best = -1;

	for (at = 0; at < count; at++)
	{
		if (ae_hint_drop(&candidates[at]) != AE_HINT_KEPT || (without & (1u << candidates[at].source)))
			continue;
		if (best < 0 || candidates[at].source < candidates[best].source ||
			(candidates[at].source == candidates[best].source && candidates[at].walk < candidates[best].walk))
		{
			best = at;
		}
	}
	return best;
}

int ae_hint_right_way(float to_goal, float to_point, float between)
{
	if (to_goal < 0.0f || to_point < 0.0f || between < 0.0f)
		return 0;
	return to_goal + between <= to_point * 1.25f + 8.0f || to_point + between <= to_goal * 1.25f + 8.0f;
}

void ae_hint_clock_reset(struct ae_hint_state *state, long now)
{
	static struct ae_hint_state const none = { 0 };

	*state = none;
	state->progress = now;
}

void ae_hint_clock_began(struct ae_hint_state *state, long now)
{
	state->phase = AE_HINT_LEADING;
	state->started = state->active = state->called = now;
	state->resume = 0;
	state->start = 0;
}

void ae_hint_clock_end(struct ae_hint_state *state, int reason, long now)
{
	state->phase = AE_HINT_COOLDOWN;
	state->progress = now;
	state->cooled = now + AE_HINT_COOL_TICKS;
	state->start = state->call = 0;
	state->ended = reason;
	state->resume = reason == AE_HINT_END_COMBAT;
	if (state->resume)
		state->cooled = now;
}

/* the progress or interruption among the events; AE_HINT_END_NONE: none */
static int interruption(struct ae_hint_events const *events)
{
	if (events->reverted)
		return AE_HINT_END_REVERT;
	if (events->checkpoint)
		return AE_HINT_END_CHECKPOINT;
	if (events->cutscene)
		return AE_HINT_END_CUTSCENE;
	if (events->combat)
		return AE_HINT_END_COMBAT;
	if (events->order)
		return AE_HINT_END_ORDER;
	if (events->damage)
		return AE_HINT_END_DAMAGE;
	if (events->kill)
		return AE_HINT_END_KILL;
	if (events->bsp)
		return AE_HINT_END_BSP;
	if (events->volume)
		return AE_HINT_END_VOLUME;
	if (events->nav)
		return AE_HINT_END_NAV;
	return AE_HINT_END_NONE;
}

/* progress on the way ends no lead: a checkpoint, new ground or an enemy down is what following it brings */
static int on_the_way(int reason)
{
	return reason == AE_HINT_END_CHECKPOINT || reason == AE_HINT_END_VOLUME || reason == AE_HINT_END_BSP ||
		reason == AE_HINT_END_KILL || reason == AE_HINT_END_DAMAGE;
}

void ae_hint_clock(struct ae_hint_state *state, struct ae_hint_events const *events, long now)
{
	int reason = interruption(events);

	state->start = state->call = 0;
	state->ended = AE_HINT_END_NONE;
	if (state->phase == AE_HINT_LEADING || state->phase == AE_HINT_WAITING)
	{
		if (on_the_way(reason))
		{
			state->active = now;
			/* (an event behind the progress in the order above still counts) */
			reason = events->nav ? AE_HINT_END_NAV : AE_HINT_END_NONE;
		}
		if (events->arrived)
			reason = AE_HINT_END_ARRIVED;
		else if (reason == AE_HINT_END_NONE && (events->leader_lost || events->nobody))
			reason = AE_HINT_END_LEADER_LOST;
		else if (reason == AE_HINT_END_NONE && now - state->active >= AE_HINT_LEAD_TICKS)
			reason = AE_HINT_END_TIME;
		if (reason != AE_HINT_END_NONE)
		{
			ae_hint_clock_end(state, reason, now);
			return;
		}
		state->phase = events->behind ? AE_HINT_WAITING : AE_HINT_LEADING;
		if (events->behind && now - state->called >= AE_HINT_RECALL_TICKS)
		{
			state->called = now;
			state->call = 1;
		}
		return;
	}
	/* (a game gone back: what was to come is no longer) */
	if (events->reverted)
		ae_hint_clock_reset(state, now);
	if (reason != AE_HINT_END_NONE || events->nobody)
		state->progress = now;
	if (state->phase == AE_HINT_COOLDOWN && now >= state->cooled)
		state->phase = AE_HINT_IDLE;
	/* (an order given after the fight: the player knows where to go) */
	if (events->order || events->cutscene)
		state->resume = 0;
	state->start = state->phase == AE_HINT_IDLE &&
		now - state->progress >= (state->resume ? AE_HINT_RESUME_TICKS : AE_HINT_STUCK_TICKS);
}

char const *ae_hint_end_name(int reason)
{
	static char const *const names[AE_HINT_ENDS] = { "none", "arrived", "checkpoint", "revert", "new ground", "section",
		"nav point", "kill", "damage", "cutscene", "order", "combat", "leader lost", "no path", "no goal", "time", "forced" };

	return reason >= 0 && reason < AE_HINT_ENDS ? names[reason] : "?";
}

int ae_hint_behind(float gap, float player_to_goal, float leader_to_goal, int waiting)
{
	return player_to_goal > leader_to_goal && gap > (waiting ? AE_HINT_CAUGHT_UP : AE_HINT_BEHIND);
}

int ae_hint_looking_back(long started, long now, float gap)
{
	return gap > AE_HINT_ARRIVED && now > started && (now - started) % AE_HINT_LOOK_EVERY >= AE_HINT_LOOK_EVERY - 30;
}

int ae_hint_stalled(float *best, long *since, float distance, long now)
{
	if (*best < 0.0f || distance < *best - 0.5f || now < *since)
	{
		*best = distance;
		*since = now;
		return 0;
	}
	return now - *since >= AE_HINT_STALL_TICKS;
}

int ae_hint_voice(unsigned int have, long member)
{
	int voices[32], count = 0, bit;

	for (bit = 0; bit < 32; bit++)
		if (have & (1u << bit))
			voices[count++] = bit;
	return count < 2 || member < 0 ? -1 : voices[member % count];
}
