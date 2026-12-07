/* ae_game_side_rules.c: PVE (campaign, co-op, Firefight) or MP (any other gametype) */
#include <stdio.h>

#include "ae_game_side_rules.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

#define UNKNOWN AE_SIDE_VARIANT_UNKNOWN
#define OTHER AE_SIDE_VARIANT_OTHER
#define FIREFIGHT AE_SIDE_VARIANT_FIREFIGHT

int main(void)
{
	/* args: in_game, engine_running, engine_firefight, scenario_solo, network_client, variant */
	/* no game: menus, lobby, loading */
	CHECK(ae_game_side_rule(0, 0, 0, 0, 0, UNKNOWN) == AE_SIDE_NONE);
	CHECK(ae_game_side_rule(0, 1, 0, 0, 0, UNKNOWN) == AE_SIDE_NONE);
	CHECK(ae_game_side_rule(0, 1, 1, 1, 0, UNKNOWN) == AE_SIDE_NONE);
	/* campaign level, alone or in split screen */
	CHECK(ae_game_side_rule(1, 0, 0, 1, 0, UNKNOWN) == AE_SIDE_PVE);
	/* network co-op: host and client */
	CHECK(ae_game_side_rule(1, 0, 0, 1, 0, UNKNOWN) == AE_SIDE_PVE);
	CHECK(ae_game_side_rule(1, 0, 0, 1, 1, UNKNOWN) == AE_SIDE_PVE);
	/* Firefight on a multiplayer map and on a campaign map */
	CHECK(ae_game_side_rule(1, 1, 1, 0, 0, UNKNOWN) == AE_SIDE_PVE);
	CHECK(ae_game_side_rule(1, 1, 1, 1, 0, UNKNOWN) == AE_SIDE_PVE);
	/* an ordinary multiplayer game */
	CHECK(ae_game_side_rule(1, 1, 0, 0, 0, UNKNOWN) == AE_SIDE_MP);
	/* a multiplayer gametype on a campaign map */
	CHECK(ae_game_side_rule(1, 1, 0, 1, 0, UNKNOWN) == AE_SIDE_MP);
	/* a client before the host's variant is in: its game's variant decides */
	CHECK(ae_game_side_rule(1, 0, 0, 0, 1, FIREFIGHT) == AE_SIDE_PVE);
	CHECK(ae_game_side_rule(1, 0, 0, 0, 1, OTHER) == AE_SIDE_MP);
	CHECK(ae_game_side_rule(1, 0, 0, 0, 1, UNKNOWN) == AE_SIDE_NONE);
	/* a multiplayer map with no engine on a machine that is no client, the UI scenario */
	CHECK(ae_game_side_rule(1, 0, 0, 0, 0, UNKNOWN) == AE_SIDE_NONE);
	CHECK(ae_game_side_rule(1, 0, 0, 0, 0, FIREFIGHT) == AE_SIDE_NONE);
	if (failures)
	{
		printf("FAILED %d\n", failures);
		return 1;
	}
	printf("ok\n");
	return 0;
}
