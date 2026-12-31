/*
AE_HINT_FILE_RULES_TEST.C

The squad hints' reader of a level file's guide points (game/ae_hint_file_rules.h), on tag data made here: the points and the
places that take them, the next one, and damaged data giving none.
*/

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ae_hint_file_rules.h"

static int failures;

#define CHECK(condition) \
	do { if (!(condition)) { printf("line %d: %s\n", __LINE__, #condition); failures++; } } while (0)

enum
{
	BASE = 0x40440000, SCENARIO = 0, SYNTAX = 0x600, NODES = 256, SYNTAX_BYTES = 0x38 + NODES * 0x14,
	STRINGS = SYNTAX + SYNTAX_BYTES, STRING_BYTES = 0x400, VOLUMES = STRINGS + STRING_BYTES, SCRIPTS = VOLUMES + 0x60 * 4,
	FLAGS = SCRIPTS + 0x5C * 2, NAMES = FLAGS + 0x5C * 2, BYTES = NAMES + 0x24 * 2, NONE_NODE = -1
};

static unsigned char tags[BYTES];
static int node_count, string_at;

static void put16(int at, unsigned value)
{
	tags[at] = (unsigned char)value;
	tags[at + 1] = (unsigned char)(value >> 8);
}

static void put32(int at, unsigned value)
{
	put16(at, value & 0xFFFF);
	put16(at + 2, value >> 16);
}

static void put_real(int at, float value)
{
	unsigned bits;

	memcpy(&bits, &value, sizeof(bits));
	put32(at, bits);
}

static void block(int at, int count, int offset)
{
	put32(at, (unsigned)count);
	put32(at + 4, BASE + (unsigned)offset);
}

static int node_new(int flags, unsigned data, unsigned string)
{
	int index = node_count++;
	int at = SYNTAX + 0x38 + index * 0x14;

	put16(at, 0x1000 + index);
	put16(at + 2, 0);
	put16(at + 6, (unsigned)flags);
	put32(at + 8, 0xFFFFFFFFu);
	put32(at + 12, string);
	put32(at + 16, data);
	return (int)(((0x1000u + index) << 16) | index);
}

static int number(float value)
{
	unsigned bits;

	memcpy(&bits, &value, sizeof(bits));
	return node_new(1, bits, 0);
}

static int constant(unsigned value)
{
	return node_new(1, value, 0);
}

static void link(int node, int next)
{
	put32(SYNTAX + 0x38 + (node & 0xFFFF) * 0x14 + 8, (unsigned)next);
}

/* a call of a function by name, its arguments */
static int call(char const *function, int count, int const *arguments)
{
	int name = node_new(1, 0, (unsigned)string_at), last = name, at;

	strcpy((char *)tags + STRINGS + string_at, function);
	string_at += (int)strlen(function) + 1;
	for (at = 0; at < count; at++)
	{
		link(last, arguments[at]);
		last = arguments[at];
	}
	return node_new(0, (unsigned)name, 0);
}

static int call1(char const *function, int a)
{
	return call(function, 1, &a);
}

static int call2(char const *function, int a, int b)
{
	int arguments[2];

	arguments[0] = a;
	arguments[1] = b;
	return call(function, 2, arguments);
}

static int in_volume(int volume)
{
	int test = constant((unsigned)volume), players = call("players", 0, NULL);

	return call2("volume_test_objects", test, players);
}

static int point(float x, float y, float z)
{
	int arguments[7];

	arguments[0] = constant(0);
	arguments[1] = constant(0);
	arguments[2] = number(x);
	arguments[3] = number(y);
	arguments[4] = number(z);
	arguments[5] = constant(0);
	arguments[6] = number(0.5f);
	return call("breadcrumbs_activate_team_nav_point_position", 7, arguments);
}

static void script(int which, int root)
{
	sprintf((char *)tags + SCRIPTS + which * 0x5C, "script_%d", which);
	put32(SCRIPTS + which * 0x5C + 0x24, (unsigned)root);
}

static void level_make(void)
{
	int body[16], arguments[4], at, n = 0, inner[4];

	memset(tags, 0, sizeof(tags));
	node_count = 0;
	string_at = 1;
	block(SCENARIO + 0x204, 2, NAMES);
	block(SCENARIO + 0x360, 4, VOLUMES);
	put32(SCENARIO + 0x474, SYNTAX_BYTES);
	put32(SCENARIO + 0x480, BASE + SYNTAX);
	put32(SCENARIO + 0x488, STRING_BYTES);
	put32(SCENARIO + 0x494, BASE + STRINGS);
	block(SCENARIO + 0x49C, 2, SCRIPTS);
	block(SCENARIO + 0x4E4, 2, FLAGS);
	for (at = 0; at < 4; at++)
	{
		sprintf((char *)tags + VOLUMES + at * 0x60 + 4, "volume_%d", at);
		put_real(VOLUMES + at * 0x60 + 0x48, (float)(10 * at));
	}
	put_real(FLAGS + 0x5C + 0x24, 7.0f);
	strcpy((char *)tags + NAMES + 0x24, "door");

	/* a script of one point: not the level's guide */
	script(0, point(99.0f, 99.0f, 99.0f));

	/* a point, its wait for a volume or a distance; a flag's, closed by a wait to leave; an object's */
	body[n++] = in_volume(3);
	body[n++] = point(1.0f, 2.0f, 3.0f);
	inner[0] = call("players", 0, NULL);
	inner[1] = number(4.0f);
	inner[2] = number(5.0f);
	inner[3] = number(6.0f);
	arguments[0] = call("objects_distance_to_position", 4, inner);
	arguments[1] = number(2.5f);
	at = call2("<", arguments[0], arguments[1]);
	body[n++] = call1("sleep_until", call2("or", in_volume(1), at));
	body[n++] = call1("breadcrumbs_deactivate_team_nav_point", constant(0));
	body[n++] = in_volume(3);
	arguments[0] = constant(0);
	arguments[1] = constant(0);
	arguments[2] = constant(1);
	body[n++] = call("breadcrumbs_activate_team_nav_point_flag", 3, arguments);
	body[n++] = call1("sleep_until", call1("not", in_volume(2)));
	arguments[2] = constant(1);
	body[n++] = call("breadcrumbs_activate_team_nav_point_object", 3, arguments);
	script(1, call("begin", n, body));
}

int main(void)
{
	static struct ae_hint_file_guides guides;
	char done[AE_HINT_GUIDES_MOST], reached[AE_HINT_GUIDES_MOST];
	struct ae_hint_file_guide const *first;
	unsigned seed = 1;
	int round, byte;

	level_make();
	CHECK(node_count <= NODES && string_at <= STRING_BYTES);
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE + SCENARIO, &guides) == 3);
	first = &guides.guides[0];
	CHECK(first->has_at && first->at[0] == 1.0f && first->at[1] == 2.0f && first->at[2] == 3.0f);
	CHECK(first->place_count == 2 && first->places[0].kind == AE_HINT_PLACE_VOLUME && !strcmp(first->places[0].name, "volume_1") &&
		first->places[0].at[0] == 10.0f);
	CHECK(first->places[1].kind == AE_HINT_PLACE_SPHERE && first->places[1].at[0] == 4.0f && first->places[1].radius == 2.5f);
	CHECK(guides.guides[1].has_at && guides.guides[1].at[0] == 7.0f && guides.guides[1].place_count == 0);
	CHECK(!guides.guides[2].has_at && !strcmp(guides.guides[2].object, "door") && !guides.guides[2].place_count);

	/* the next point */
	memset(done, 0, sizeof(done));
	memset(reached, 0, sizeof(reached));
	CHECK(ae_hint_file_pick(&guides, done, reached, 1) == 0);
	CHECK(ae_hint_file_pick(&guides, done, reached, 0) == -1);
	reached[0] = 1;
	CHECK(ae_hint_file_pick(&guides, done, reached, 1) == -1);   /* at it, its place not yet: nothing */
	done[0] = 1;
	CHECK(ae_hint_file_pick(&guides, done, reached, 0) == 1);
	reached[1] = 1;
	CHECK(ae_hint_file_pick(&guides, done, reached, 0) == 2);    /* one without places is passed by being at it */
	reached[2] = 1;
	CHECK(ae_hint_file_pick(&guides, done, reached, 0) == -1);

	/* damaged: nothing, or what is still sound, never a read outside the data (run under the sanitizers) */
	CHECK(ae_hint_file_read(NULL, BYTES, BASE, BASE, &guides) == 0);
	CHECK(ae_hint_file_read(tags, 16, BASE, BASE, &guides) == 0);
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE - 4, &guides) == 0);
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE + BYTES, &guides) == 0);
	put32(SCENARIO + 0x480, 0xFFFFFFF0u);
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE + SCENARIO, &guides) == 0);
	level_make();
	put32(SCENARIO + 0x49C, 0x7FFFFFFFu);
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE + SCENARIO, &guides) == 0);
	level_make();
	block(SCENARIO + 0x360, 4000, VOLUMES);
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE + SCENARIO, &guides) == 3 && guides.guides[0].place_count == 1);
	/* every argument chain back on itself */
	level_make();
	for (byte = 0; byte < node_count; byte++)
		link(byte, (int)(((0x1000u + byte) << 16) | byte));
	CHECK(ae_hint_file_read(tags, BYTES, BASE, BASE + SCENARIO, &guides) >= 0);

	/* a foreign or broken file: random bytes over a level, in exact-size memory */
	for (round = 0; round < 3000; round++)
	{
		unsigned char *copy = (unsigned char *)malloc(BYTES);
		int changes, size = BYTES;

		level_make();
		memcpy(copy, tags, BYTES);
		for (changes = 0; changes < 1 + round % 64; changes++)
		{
			seed = seed * 1103515245u + 12345u;
			byte = (int)((seed >> 8) % BYTES);
			seed = seed * 1103515245u + 12345u;
			copy[byte] = (unsigned char)(seed >> 16);
		}
		CHECK(ae_hint_file_read(copy, (unsigned)size, BASE, BASE + SCENARIO, &guides) <= AE_HINT_GUIDES_MOST);
		free(copy);
	}

	if (failures)
		printf("%d failures\n", failures);
	return failures != 0;
}
