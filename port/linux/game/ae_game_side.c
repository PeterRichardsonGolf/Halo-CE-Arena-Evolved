/*
AE_GAME_SIDE.C

The engine's side of ae_game_side.h: the rule's inputs read from the game now running.
*/

#include "cseries.h"
#include <xtl.h>
#include "game/game.h"
#include "game/game_engine.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"

#include "ae_game_side.h"
#include "halo_firefight.h"

/* the variant a network client was told of; a client with no game of its own yet knows none */
static int network_variant(void)
{
	struct network_game *game = network_game_get_game();

	if (game == NULL)
		return AE_SIDE_VARIANT_UNKNOWN;
	return game->variant.game_engine_index == game_engine_firefight ? AE_SIDE_VARIANT_FIREFIGHT : AE_SIDE_VARIANT_OTHER;
}

static enum ae_game_side side(int in_game)
{
	struct scenario *scenario = global_scenario_try_and_get();
	int client = game_connection() == _game_connection_network_client;

	return ae_game_side_rule(in_game, game_engine_running(), firefight_active(),
		scenario != NULL && scenario->type == _scenario_type_solo, client, client ? network_variant() : AE_SIDE_VARIANT_UNKNOWN);
}

enum ae_game_side ae_game_side(void)
{
	return side(game_in_progress());
}

enum ae_game_side ae_game_side_loading(void)
{
	return side(1);
}

int ae_game_is_pve(void)
{
	return ae_game_side() == AE_SIDE_PVE;
}

int ae_game_is_mp(void)
{
	return ae_game_side() == AE_SIDE_MP;
}

int ae_game_is_campaign(void)
{
	int client = game_connection() == _game_connection_network_client;

	return ae_game_side() == AE_SIDE_PVE && !firefight_active() && !(client && network_variant() == AE_SIDE_VARIANT_FIREFIGHT);
}
