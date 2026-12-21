/*
AE_SKULLS_STATUS.C

What decides whether the enemies of a campaign level carry skulls, said: DEV MODE's `carried status` verb, and once a campaign level loads
(skulls.c, which tells its own two statics through ae_skulls_state).
*/

#include <stdio.h>

#include "cseries.h"
#include "cseries/errors.h"
#include "game/game.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_groups.h"
#include "items/weapon_definitions.h"

#include "halo_skulls.h"

extern int config_boolean(char const *name);

/* skulls.c's: whether the game's enemies drop skulls to a client, and whether the carried skull's tag is made */
void ae_skulls_state(int *remote_drops, int *carried_made);

static void inputs_text(char *text, long size, char const *lead)
{
	struct network_game *game = network_game_get_game();
	int remote_drops, carried_made;

	ae_skulls_state(&remote_drops, &carried_made);
	snprintf(text, (size_t)size, "%s: skulls %d, unlock_mode %d, all_unlocked %d, distributed_client %d, network_game %d, engine %d, remote_drops %d, "
		"tag %d -> wanted %d", lead, config_boolean("game.skulls") != 0, (int)skulls_unlock_mode(), config_boolean("game.skulls_all_unlocked") != 0,
		network_game_distributed_client() != 0, game != NULL, game ? (int)game->variant.game_engine_index : -1, remote_drops,
		tag_loaded(WEAPON_DEFINITION_TAG, SKULLS_CARRIED_TAG) != NONE, skulls_carried_wanted());
}

void skulls_dev_status(char *text, long size)
{
	char inputs[400];
	int remote_drops, carried_made;

	inputs_text(inputs, (long)sizeof(inputs), "skulls status");
	ae_skulls_state(&remote_drops, &carried_made);
	snprintf(text, (size_t)size, "%s, the enemies %s", inputs, carried_made ? "carry skulls" : "carry no skull");
}

/* (every input of the decision, for the next look at a level with no skull to be found) */
void ae_skulls_carried_inputs_log(long scenario_tag_index)
{
	char inputs[400];

	if (scenario_tag_index != NONE && scenario_definition_get(scenario_tag_index)->type == _scenario_type_solo)
	{
		inputs_text(inputs, (long)sizeof(inputs), "skulls: carried inputs");
		error(_error_silent, "%s", inputs);
	}
}
