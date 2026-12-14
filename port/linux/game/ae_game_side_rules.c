/* ae_game_side_rules.h */

#include "ae_game_side_rules.h"

enum ae_game_side ae_game_side_rule(int in_game, int engine_running, int engine_firefight, int scenario_solo,
	int network_client, int network_variant_engine)
{
	if (!in_game)
		return AE_SIDE_NONE;
	if (engine_firefight)
		return AE_SIDE_PVE;
	if (engine_running)
		return AE_SIDE_MP;
	if (scenario_solo)
		return AE_SIDE_PVE;
	if (network_client && network_variant_engine == AE_SIDE_VARIANT_FIREFIGHT)
		return AE_SIDE_PVE;
	if (network_client && network_variant_engine == AE_SIDE_VARIANT_OTHER)
		return AE_SIDE_MP;
	return AE_SIDE_NONE;
}
