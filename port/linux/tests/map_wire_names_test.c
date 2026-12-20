/*
MAP_WIRE_NAMES_TEST.C

Tests of Halo PC maps' names in the game's protocol
(port/linux/game/map_wire_names.c): a host's HaloMD map named as
ChupathingyCE names it, Halo PC's own maps and every other level left as
they are, ChupathingyCE's names read back (and names that are no plain file
name left alone), and what a client says back named as its host did. Built
with network_extensions_stubs' cseries.h and run by
tools/test_map_wire_names.py; exits nonzero on a failure.
*/

#include "../game/map_wire_names.c"

#include <stdio.h>

static int failures;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			failures++; \
		} \
	} while (0)

static boolean from_level(char const *level, boolean halo_pc_map, char const *expected)
{
	char wire[128];
	boolean changed = map_wire_name_from_level(level, halo_pc_map, wire, sizeof(wire));

	return !strcmp(wire, expected) && changed == (strcmp(level, expected) != 0);
}

static boolean to_level(char const *wire, char const *expected)
{
	char level[128];
	boolean changed = map_wire_name_to_level(wire, level, sizeof(level));

	return !strcmp(level, expected) && changed == (strcmp(wire, expected) != 0);
}

static void test_host_names(void)
{
	char small[16];

	CHECK(from_level("custom_maps\\bgplus_5", TRUE, "maps_md\\bgplus_5.md"));
	CHECK(from_level("Custom_Maps\\Sphere 1", TRUE, "maps_md\\Sphere 1.md"));
	/* (a Custom Edition map, version 609) */
	CHECK(from_level("custom_maps\\bgplus_5", FALSE, "custom_maps\\bgplus_5"));
	/* (Halo PC's own: ChupathingyCE matches either edition's file) */
	CHECK(from_level("custom_maps\\bloodgulch", TRUE, "custom_maps\\bloodgulch"));
	CHECK(from_level("custom_maps\\A30", TRUE, "custom_maps\\A30"));
	/* (the game's own levels, MCC's) */
	CHECK(from_level("levels\\test\\bloodgulch\\bloodgulch", TRUE, "levels\\test\\bloodgulch\\bloodgulch"));
	CHECK(from_level("mcc_maps\\something", TRUE, "mcc_maps\\something"));
	/* (no plain file name: as it is) */
	CHECK(from_level("custom_maps\\", TRUE, "custom_maps\\"));
	CHECK(from_level("custom_maps\\sub\\map", TRUE, "custom_maps\\sub\\map"));
	CHECK(from_level("custom_maps\\.hidden", TRUE, "custom_maps\\.hidden"));
	CHECK(from_level("custom_maps\\caf\xc3\xa9", TRUE, "custom_maps\\caf\xc3\xa9"));
	/* (too long for the buffer: as it is, cut, never a half name) */
	CHECK(!map_wire_name_from_level("custom_maps\\bgplus_5", TRUE, small, sizeof(small)));
	CHECK(!strncmp(small, "custom_maps\\bgp", sizeof(small) - 1));
}

static void test_client_names(void)
{
	char level[16];

	CHECK(to_level("maps_md\\bgplus_5.md", "custom_maps\\bgplus_5"));
	CHECK(to_level("MAPS_PC\\bloodgulch.PC", "custom_maps\\bloodgulch"));
	CHECK(to_level("maps_md\\a.b.md", "custom_maps\\a.b"));
	/* (every other name as it is) */
	CHECK(to_level("custom_maps\\bgplus_5", "custom_maps\\bgplus_5"));
	CHECK(to_level("levels\\test\\carousel\\carousel", "levels\\test\\carousel\\carousel"));
	CHECK(to_level("maps_cex\\bloodgulch.cex", "maps_cex\\bloodgulch.cex"));
	CHECK(to_level("maps_md\\bgplus_5.pc", "maps_md\\bgplus_5.pc"));
	/* (another machine's: no folder, no way out of custom_maps, no empty
	name, nothing a file name may not have) */
	CHECK(to_level("maps_md\\.md", "maps_md\\.md"));
	CHECK(to_level("maps_md\\..\\x.md", "maps_md\\..\\x.md"));
	CHECK(to_level("maps_md\\sub\\x.md", "maps_md\\sub\\x.md"));
	CHECK(to_level("maps_md\\x/y.md", "maps_md\\x/y.md"));
	CHECK(to_level("maps_md\\..md", "maps_md\\..md"));
	CHECK(to_level("maps_md\\x:y.md", "maps_md\\x:y.md"));
	CHECK(to_level("maps_md\\x .md", "maps_md\\x .md"));
	CHECK(to_level("maps_md\\0123456789012345678901234567890123456789012345678901.md",
		"maps_md\\0123456789012345678901234567890123456789012345678901.md"));
	CHECK(to_level("maps_md\\012345678901234567890123456789012345678901234567890.md",
		"custom_maps\\012345678901234567890123456789012345678901234567890"));
	/* (too long for the buffer: not made) */
	CHECK(!map_wire_name_to_level("maps_md\\bgplus_5.md", level, sizeof(level)));
	CHECK(to_level("", ""));
}

/* both ways: a host's name read back is its level */
static void test_round_trip(void)
{
	char wire[128], level[128];

	map_wire_name_from_level("custom_maps\\hugeass_1a2b3c4d", TRUE, wire, sizeof(wire));
	map_wire_name_to_level(wire, level, sizeof(level));
	CHECK(!strcmp(level, "custom_maps\\hugeass_1a2b3c4d"));
}

static void test_said_back(void)
{
	char wire[256];

	map_wire_name_remember("maps_pc\\bloodgulch.pc", "custom_maps\\bloodgulch");
	map_wire_name_for_host("custom_maps\\bloodgulch", wire, sizeof(wire));
	CHECK(!strcmp(wire, "maps_pc\\bloodgulch.pc"));
	/* (another level: as it is) */
	map_wire_name_for_host("custom_maps\\carousel", wire, sizeof(wire));
	CHECK(!strcmp(wire, "custom_maps\\carousel"));
	map_wire_name_remember(NULL, NULL);
	map_wire_name_for_host("custom_maps\\bloodgulch", wire, sizeof(wire));
	CHECK(!strcmp(wire, "custom_maps\\bloodgulch"));
}

int main(void)
{
	test_host_names();
	test_client_names();
	test_round_trip();
	test_said_back();
	if (failures)
	{
		printf("%d failures\n", failures);
		return 1;
	}
	printf("all passed\n");
	return 0;
}
