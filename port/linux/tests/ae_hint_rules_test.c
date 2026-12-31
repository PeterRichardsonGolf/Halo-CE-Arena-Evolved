#include <stdio.h>
#include <string.h>
#include "ae_hint_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static struct ae_hint_node tree[32];
static int nodes, reads;

static int read_tree(void *context, long expression, struct ae_hint_node *node)
{
	(void)context;
	reads++;
	if (expression < 0 || expression >= nodes)
		return 0;
	*node = tree[expression];
	return 1;
}

static long node(int op, long first, long next, long index, float value)
{
	tree[nodes].op = op;
	tree[nodes].first = first;
	tree[nodes].next = next;
	tree[nodes].index = index;
	tree[nodes].value = value;
	return nodes++;
}

/* (volume_test_objects <volume> (players)), and the argument after it */
static long volume_test(int op, long volume, int who, long next)
{
	long objects = node(who, -1, -1, 0, 0.0f);

	return node(op, node(AE_HINT_OP_VOLUME, -1, objects, volume, 0.0f), next, 0, 0.0f);
}

static struct ae_hint_target targets[4];

static int scan(long root)
{
	memset(targets, 0, sizeof targets);
	reads = 0;
	return ae_hint_scan(read_tree, NULL, root, targets, 4);
}

static struct ae_hint_candidate candidate(int source, float walk)
{
	struct ae_hint_candidate made = { 0, 0, 0, 1, 0, 0.0f, 0 };

	made.source = source;
	made.walk = walk;
	return made;
}

/* THE LEAD: the stuck clock, its resets and ends, the call back and the cool-down */
static struct ae_hint_events one_event(int which)
{
	struct ae_hint_events events = { 0 };
	int *const fields[] = { &events.checkpoint, &events.reverted, &events.volume, &events.bsp, &events.nav, &events.kill,
		&events.damage, &events.cutscene, &events.order, &events.combat, &events.nobody, &events.arrived, &events.leader_lost,
		&events.behind };

	if (which >= 0)
		*fields[which] = 1;
	return events;
}

static void lead_clock(void)
{
	/* by one_event's field: why a lead ends */
	static int const ends[] = { AE_HINT_END_CHECKPOINT, AE_HINT_END_REVERT, AE_HINT_END_VOLUME, AE_HINT_END_BSP,
		AE_HINT_END_NAV, AE_HINT_END_KILL, AE_HINT_END_DAMAGE, AE_HINT_END_CUTSCENE, AE_HINT_END_ORDER, AE_HINT_END_COMBAT,
		AE_HINT_END_LEADER_LOST, AE_HINT_END_ARRIVED, AE_HINT_END_LEADER_LOST };
	struct ae_hint_events quiet = one_event(-1), events;
	struct ae_hint_state state;
	long now = 1000;
	int which;
	float best = -1.0f;
	long since = 0;

	/* stuck after the whole time, not a tick before */
	ae_hint_clock_reset(&state, now);
	ae_hint_clock(&state, &quiet, now + AE_HINT_STUCK_TICKS - 1);
	CHECK(!state.start);
	ae_hint_clock(&state, &quiet, now + AE_HINT_STUCK_TICKS);
	CHECK(state.start);
	/* each progress, an order, a fight and nobody there: the clock starts again */
	for (which = 0; which <= 10; which++)
	{
		events = one_event(which);
		ae_hint_clock_reset(&state, now);
		ae_hint_clock(&state, &events, now + 100);
		ae_hint_clock(&state, &quiet, now + 100 + AE_HINT_STUCK_TICKS - 1);
		CHECK(!state.start);
		ae_hint_clock(&state, &quiet, now + 100 + AE_HINT_STUCK_TICKS);
		CHECK(state.start);
	}
	/* a game gone back: the clock from there, not waiting for a time to come */
	ae_hint_clock_reset(&state, 100000);
	events = one_event(1);
	ae_hint_clock(&state, &events, now);
	ae_hint_clock(&state, &quiet, now + AE_HINT_STUCK_TICKS);
	CHECK(state.start);
	/* each end of a lead; progress on the way (checkpoint, volume, section, kill, damage) ends none and gives it time */
	for (which = 0; which <= 12; which++)
	{
		int goes_on = which == 0 || which == 2 || which == 3 || which == 5 || which == 6;

		events = one_event(which);
		ae_hint_clock_reset(&state, now);
		ae_hint_clock_began(&state, now);
		ae_hint_clock(&state, &events, now + 30);
		if (goes_on)
		{
			CHECK(state.ended == AE_HINT_END_NONE && state.phase == AE_HINT_LEADING);
			ae_hint_clock(&state, &quiet, now + 30 + AE_HINT_LEAD_TICKS - 1);
			CHECK(state.phase == AE_HINT_LEADING);
			ae_hint_clock(&state, &quiet, now + 30 + AE_HINT_LEAD_TICKS);
			CHECK(state.ended == AE_HINT_END_TIME);
		}
		else
			CHECK(state.ended == ends[which] && state.phase == AE_HINT_COOLDOWN && !state.call);
	}
	/* a fight ends it, and soon after the last of the fight another starts; an order since: the whole stuck time */
	for (which = 0; which < 2; which++)
	{
		events = one_event(9);
		ae_hint_clock_reset(&state, now);
		ae_hint_clock_began(&state, now);
		ae_hint_clock(&state, &events, now + 30);
		CHECK(state.ended == AE_HINT_END_COMBAT);
		ae_hint_clock(&state, &events, now + 300);
		if (which)
			events = one_event(8);
		ae_hint_clock(&state, &events, now + 330);
		ae_hint_clock(&state, &quiet, now + 330 + AE_HINT_RESUME_TICKS - 1);
		CHECK(!state.start);
		ae_hint_clock(&state, &quiet, now + 330 + AE_HINT_RESUME_TICKS);
		CHECK(state.start == !which);
		ae_hint_clock(&state, &quiet, now + 330 + AE_HINT_STUCK_TICKS);
		CHECK(state.start);
	}
	/* arrived over the volume entered on arriving */
	events = one_event(11);
	events.volume = 1;
	ae_hint_clock_reset(&state, now);
	ae_hint_clock_began(&state, now);
	ae_hint_clock(&state, &events, now + 30);
	CHECK(state.ended == AE_HINT_END_ARRIVED);
	/* out of time */
	ae_hint_clock_reset(&state, now);
	ae_hint_clock_began(&state, now);
	ae_hint_clock(&state, &quiet, now + AE_HINT_LEAD_TICKS - 1);
	CHECK(state.phase == AE_HINT_LEADING && state.ended == AE_HINT_END_NONE);
	ae_hint_clock(&state, &quiet, now + AE_HINT_LEAD_TICKS);
	CHECK(state.ended == AE_HINT_END_TIME);
	/* the cool-down, then the whole stuck time */
	now += AE_HINT_LEAD_TICKS;
	ae_hint_clock(&state, &quiet, now + AE_HINT_COOL_TICKS - 1);
	CHECK(!state.start && state.phase == AE_HINT_COOLDOWN);
	ae_hint_clock(&state, &quiet, now + AE_HINT_COOL_TICKS);
	CHECK(state.start);
	/* behind: it waits, and calls back no oftener than the limit; caught up, it leads */
	events = one_event(13);
	ae_hint_clock_reset(&state, now);
	ae_hint_clock_began(&state, now);
	ae_hint_clock(&state, &events, now + 30);
	CHECK(state.phase == AE_HINT_WAITING && !state.call);
	ae_hint_clock(&state, &events, now + AE_HINT_RECALL_TICKS);
	CHECK(state.call);
	ae_hint_clock(&state, &events, now + AE_HINT_RECALL_TICKS + 15);
	CHECK(!state.call);
	ae_hint_clock(&state, &events, now + 2 * AE_HINT_RECALL_TICKS);
	CHECK(state.call);
	ae_hint_clock(&state, &quiet, now + 2 * AE_HINT_RECALL_TICKS + 15);
	CHECK(state.phase == AE_HINT_LEADING && !state.call);
	/* behind only when farther from the goal than the leader: one who passes it is not waited for */
	CHECK(ae_hint_behind(11.0f, 40.0f, 29.0f, 0) && !ae_hint_behind(11.0f, 18.0f, 29.0f, 0));
	CHECK(!ae_hint_behind(8.0f, 40.0f, 32.0f, 0) && ae_hint_behind(8.0f, 40.0f, 32.0f, 1));
	CHECK(ae_hint_looking_back(0, AE_HINT_LOOK_EVERY - 1, 8.0f) && !ae_hint_looking_back(0, 30, 8.0f) &&
		!ae_hint_looking_back(0, AE_HINT_LOOK_EVERY - 1, 2.0f));
	/* a way shut: no nearer for the whole stall time */
	CHECK(!ae_hint_stalled(&best, &since, 10.0f, 0) && !ae_hint_stalled(&best, &since, 9.8f, AE_HINT_STALL_TICKS - 1));
	CHECK(ae_hint_stalled(&best, &since, 9.8f, AE_HINT_STALL_TICKS));
	CHECK(!ae_hint_stalled(&best, &since, 9.0f, AE_HINT_STALL_TICKS + 1));
	/* the voice: a level with the lines, with one, with none */
	CHECK(ae_hint_voice(0x3f, 0) == 0 && ae_hint_voice(0x3f, 7) == 1 && ae_hint_voice(0x24, 1) == 5);
	CHECK(ae_hint_voice(0x4, 0) == -1 && ae_hint_voice(0, 0) == -1);
}

int main(void)
{
	struct ae_hint_candidate all[5];
	long at;

	/* a volume the player is waited for in; another object's is no goal */
	nodes = 0;
	CHECK(scan(volume_test(AE_HINT_OP_VOLUME_ANY, 7, AE_HINT_OP_PLAYERS, -1)) == 1 && targets[0].kind == AE_HINT_TARGET_VOLUME &&
		targets[0].index == 7 && !targets[0].negated && !targets[0].all);
	CHECK(scan(volume_test(AE_HINT_OP_VOLUME_ANY, 7, AE_HINT_OP_OTHER, -1)) == 0);
	CHECK(scan(volume_test(AE_HINT_OP_VOLUME_ALL, 7, AE_HINT_OP_PLAYERS, -1)) == 1 && targets[0].all);

	/* (or (volume a) (not (volume b)) (not (not (volume c)))) */
	nodes = 0;
	at = volume_test(AE_HINT_OP_VOLUME_ANY, 3, AE_HINT_OP_PLAYERS, -1);
	at = node(AE_HINT_OP_NOT, node(AE_HINT_OP_NOT, at, -1, 0, 0.0f), -1, 0, 0.0f);
	at = node(AE_HINT_OP_NOT, volume_test(AE_HINT_OP_VOLUME_ANY, 2, AE_HINT_OP_PLAYERS, -1), at, 0, 0.0f);
	at = node(AE_HINT_OP_ANY_OF, volume_test(AE_HINT_OP_VOLUME_ANY, 1, AE_HINT_OP_PLAYERS, at), -1, 0, 0.0f);
	CHECK(scan(at) == 3 && targets[0].index == 1 && !targets[0].negated && targets[1].index == 2 && targets[1].negated &&
		targets[2].index == 3 && !targets[2].negated);

	/* (< 0 (device_group_get g)): a switch to press; (= 0 (device_get_position d)): a door that closes */
	nodes = 0;
	at = node(AE_HINT_OP_GROUP_VALUE, node(AE_HINT_OP_GROUP, -1, -1, 5, 0.0f), -1, 0, 0.0f);
	at = node(AE_HINT_OP_LESS, node(AE_HINT_OP_NUMBER, -1, at, 0, 0.0f), -1, 0, 0.0f);
	CHECK(scan(at) == 1 && targets[0].kind == AE_HINT_TARGET_GROUP && targets[0].index == 5 && !targets[0].negated);
	nodes = 0;
	at = node(AE_HINT_OP_DEVICE_VALUE, node(AE_HINT_OP_DEVICE, -1, -1, 6, 0.0f), -1, 0, 0.0f);
	at = node(AE_HINT_OP_EQUAL, node(AE_HINT_OP_NUMBER, -1, at, 0, 0.0f), -1, 0, 0.0f);
	CHECK(scan(at) == 1 && targets[0].kind == AE_HINT_TARGET_DEVICE && targets[0].negated);
	tree[2].value = 1.0f;
	CHECK(scan(at) == 1 && !targets[0].negated);
	/* (> (device_get_position d) 0.4) opens, (< ...) closes */
	nodes = 0;
	at = node(AE_HINT_OP_NUMBER, -1, -1, 0, 0.4f);
	at = node(AE_HINT_OP_DEVICE_VALUE, node(AE_HINT_OP_DEVICE, -1, -1, 6, 0.0f), at, 0, 0.0f);
	at = node(AE_HINT_OP_GREATER, at, -1, 0, 0.0f);
	CHECK(scan(at) == 1 && !targets[0].negated);
	tree[at].op = AE_HINT_OP_LESS;
	CHECK(scan(at) == 1 && targets[0].negated);

	/* a wait of the level's guide points is not the mission's */
	nodes = 0;
	at = node(AE_HINT_OP_GUIDE, -1, node(AE_HINT_OP_NUMBER, -1, -1, 0, 4.0f), 0, 0.0f);
	at = node(AE_HINT_OP_GREATER, at, -1, 0, 0.0f);
	at = node(AE_HINT_OP_ANY_OF, volume_test(AE_HINT_OP_VOLUME_ANY, 1, AE_HINT_OP_PLAYERS, at), -1, 0, 0.0f);
	CHECK(scan(at) == 0);

	/* damaged: an argument that is its own next, one that is its own first, an index past the table */
	nodes = 0;
	at = node(AE_HINT_OP_ANY_OF, 1, -1, 0, 0.0f);
	node(AE_HINT_OP_OTHER, -1, 1, 0, 0.0f);
	CHECK(scan(at) == 0 && reads <= AE_HINT_NODES_MOST);
	nodes = 0;
	at = node(AE_HINT_OP_NOT, 0, 0, 0, 0.0f);
	CHECK(scan(at) == 0 && reads <= AE_HINT_NODES_MOST);
	nodes = 0;
	at = node(AE_HINT_OP_VOLUME_ANY, 900, -1, 0, 0.0f);
	CHECK(scan(at) == 0 && scan(-1) == 0 && scan(77) == 0);

	/* the order of the sources, then the shortest walk */
	all[0] = candidate(AE_HINT_SOURCE_PLACE, 5.0f);
	all[1] = candidate(AE_HINT_SOURCE_PLACE, 3.0f);
	CHECK(ae_hint_choose(all, 2, 0) == 1);
	all[2] = candidate(AE_HINT_SOURCE_SWITCH, 50.0f);
	CHECK(ae_hint_choose(all, 3, 0) == 2);
	all[3] = candidate(AE_HINT_SOURCE_NAV, 90.0f);
	CHECK(ae_hint_choose(all, 4, 0) == 3);
	all[4] = candidate(AE_HINT_SOURCE_GUIDE, 200.0f);
	CHECK(ae_hint_choose(all, 5, 0) == 4 && ae_hint_choose(all, 5, 1u << AE_HINT_SOURCE_GUIDE) == 3);
	CHECK(ae_hint_choose(all, 0, 0) == -1);
	/* the way out of the section only with nothing in it */
	all[1] = candidate(AE_HINT_SOURCE_EXIT, 1.0f);
	CHECK(ae_hint_choose(all, 2, 0) == 0 && ae_hint_choose(all + 1, 1, 0) == 0);

	/* each reason to drop one */
	all[0] = candidate(AE_HINT_SOURCE_PLACE, 5.0f);
	CHECK(ae_hint_drop(&all[0]) == AE_HINT_KEPT);
	all[0].visited = 1;
	CHECK(ae_hint_drop(&all[0]) == AE_HINT_DROP_VISITED && ae_hint_choose(all, 1, 0) == -1);
	all[0].walk = -1.0f;
	CHECK(ae_hint_drop(&all[0]) == AE_HINT_DROP_NO_WALK);
	all[0].floor = 0;
	CHECK(ae_hint_drop(&all[0]) == AE_HINT_DROP_NO_FLOOR);
	all[0].inside = 1;
	CHECK(ae_hint_drop(&all[0]) == AE_HINT_DROP_INSIDE);
	all[0].negated = 1;
	CHECK(ae_hint_drop(&all[0]) == AE_HINT_DROP_LEAVE);

	/* the right way: the goal on the way to the point, or the point on the way to the goal; behind the player is the wrong one */
	CHECK(ae_hint_right_way(20.0f, 60.0f, 40.0f) && ae_hint_right_way(60.0f, 20.0f, 40.0f));
	CHECK(!ae_hint_right_way(30.0f, 40.0f, 70.0f));
	CHECK(!ae_hint_right_way(-1.0f, 40.0f, 5.0f) && !ae_hint_right_way(5.0f, 40.0f, -1.0f));

	lead_clock();

	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
